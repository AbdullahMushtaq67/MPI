from flask import Flask, request, jsonify, send_from_directory
from flask_cors import CORS
from collections import Counter
import re
import os
import tempfile
import subprocess
from pathlib import Path
import shutil
import shlex

try:
    TOKEN_RE = re.compile(r"\p{L}[\p{L}'-]*", re.UNICODE)
except re.error:
    TOKEN_RE = re.compile(r"[A-Za-zÀ-ÖØ-öø-ÿ0-9_''-]+")

FRONTEND_DIR = os.path.join(os.path.dirname(__file__), '..', 'frontend')
BASE_DIR = Path(__file__).resolve().parent
MPI_BIN = BASE_DIR / 'mapreduce'
MPI_OUTPUT = BASE_DIR / 'output.txt'

app = Flask(__name__, static_folder=FRONTEND_DIR, static_url_path='')
CORS(app)


def tokenize(text):
    text = text.lower()
    try:
        return TOKEN_RE.findall(text)
    except Exception:
        return re.findall(r"[A-Za-z0-9_''-]+", text)


def parse_output_file(path):
    counts = {}
    if not path.exists():
        return counts
    with path.open('r', encoding='utf-8', errors='ignore') as f:
        for raw in f:
            line = raw.strip()
            if not line:
                continue
            if line.startswith('===') or line.startswith('Total unique words:'):
                continue
            m = re.match(r'^(.*?)\s+(\d+)$', line)
            if m:
                key = m.group(1).strip()
                val = int(m.group(2))
                if key:
                    counts[key] = val
    return counts


def is_elf_binary(path):
    try:
        with path.open('rb') as f:
            return f.read(4) == b'\x7fELF'
    except OSError:
        return False


def to_wsl_path(path):
    s = str(path)
    if len(s) > 2 and s[1] == ':':
        drive = s[0].lower()
        rest = s[2:].replace('\\', '/')
        if rest.startswith('/'):
            rest = rest[1:]
        return f'/mnt/{drive}/{rest}'
    return s.replace('\\', '/')


def has_wsl_mpirun():
    probe = subprocess.run(
        ['wsl', '-e', 'bash', '-lc', 'command -v mpirun >/dev/null 2>&1'],
        capture_output=True,
        text=True,
        check=False,
    )
    return probe.returncode == 0


def build_mpi_command(proc_count, input_path, log_mode):
    extra = ['--log'] if log_mode else []
    elf_binary = is_elf_binary(MPI_BIN)

    # Linux/macOS native path
    if os.name != 'nt':
        return ['mpirun', '--oversubscribe', '-np', str(proc_count), str(MPI_BIN), input_path] + extra

    # Windows + ELF binary must run through WSL
    if elf_binary:
        if not has_wsl_mpirun():
            raise RuntimeError('MPI launcher not found. Install OpenMPI in WSL or run backend inside Linux/WSL.')
        base_wsl = shlex.quote(to_wsl_path(BASE_DIR))
        bin_wsl = shlex.quote(to_wsl_path(MPI_BIN))
        input_wsl = shlex.quote(to_wsl_path(input_path))
        log_flag = ' --log' if log_mode else ''
        cmd = f'cd {base_wsl} && mpirun --oversubscribe -np {proc_count} {bin_wsl} {input_wsl}{log_flag}'
        return ['wsl', '-e', 'bash', '-lc', cmd]

    # Windows native binary path
    launcher = shutil.which('mpirun') or shutil.which('mpiexec')
    if not launcher:
        raise RuntimeError('MPI launcher not found in PATH (mpirun/mpiexec).')
    name = os.path.basename(launcher).lower()
    if 'mpiexec' in name:
        return [launcher, '-n', str(proc_count), str(MPI_BIN), input_path] + extra
    return [launcher, '--oversubscribe', '-np', str(proc_count), str(MPI_BIN), input_path] + extra


def run_mpi_analysis(text, workers, log_mode=False):
    if workers < 1:
        workers = 1
    workers = min(workers, 16)
    if not MPI_BIN.exists():
        raise RuntimeError(f'MPI binary not found at {MPI_BIN}')

    proc_count = workers + 1
    with tempfile.NamedTemporaryFile('w', suffix='.txt', delete=False, dir=str(BASE_DIR), encoding='utf-8') as tf:
        tf.write(text)
        input_path = tf.name

    cmd = build_mpi_command(proc_count, input_path, log_mode)

    try:
        proc = subprocess.run(
            cmd,
            cwd=str(BASE_DIR),
            capture_output=True,
            text=True,
            timeout=60,
            check=False,
        )
    finally:
        try:
            os.remove(input_path)
        except OSError:
            pass

    output = (proc.stdout or '') + ('\n' + proc.stderr if proc.stderr else '')
    logs = [ln for ln in output.splitlines() if ln.strip()]

    if proc.returncode != 0:
        raise RuntimeError('MPI execution failed: ' + (' | '.join(logs[-6:]) if logs else 'unknown error'))

    counts = parse_output_file(MPI_OUTPUT)
    top = sorted(counts.items(), key=lambda kv: kv[1], reverse=True)[:12]
    total = sum(counts.values())
    return {
        'totalWords': total,
        'uniqueWords': len(counts),
        'counts': counts,
        'top': [[k, v] for k, v in top],
        'workers': workers,
        'logs': logs[-120:],
    }


@app.route('/')
def index():
    return send_from_directory(FRONTEND_DIR, 'index_clean.html')


@app.route('/analyze', methods=['POST'])
def analyze():
    data = request.get_json(force=True) or {}
    text = data.get('text', '')
    use_mpi = bool(data.get('useMPI', False))
    workers = int(data.get('workers', 1) or 1)
    mode = str(data.get('mode', 'wc') or 'wc').lower()

    if use_mpi:
        try:
            result = run_mpi_analysis(text, workers, log_mode=(mode == 'log'))
            result['ok'] = True
            return jsonify(result)
        except Exception as e:
            return jsonify({'ok': False, 'error': str(e)}), 500

    tokens = tokenize(text)
    counts = Counter(tokens)
    total = len(tokens)
    unique = len(counts)
    top = counts.most_common(12)
    return jsonify({
        'ok': True,
        'totalWords': total,
        'uniqueWords': unique,
        'counts': dict(counts),
        'top': [[k, v] for k, v in top]
    })


if __name__ == '__main__':
    app.run(host='0.0.0.0', port=5000, debug=False)
