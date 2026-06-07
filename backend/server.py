from flask import Flask, request, jsonify, send_from_directory
from flask_cors import CORS
from collections import Counter
import re
import os

try:
    TOKEN_RE = re.compile(r"\p{L}[\p{L}'-]*", re.UNICODE)
except re.error:
    TOKEN_RE = re.compile(r"[A-Za-zÀ-ÖØ-öø-ÿ0-9_''-]+")

FRONTEND_DIR = os.path.join(os.path.dirname(__file__), '..', 'frontend')

app = Flask(__name__, static_folder=FRONTEND_DIR, static_url_path='')
CORS(app)


def tokenize(text):
    text = text.lower()
    try:
        return TOKEN_RE.findall(text)
    except Exception:
        return re.findall(r"[A-Za-z0-9_''-]+", text)


@app.route('/')
def index():
    return send_from_directory(FRONTEND_DIR, 'index.html')


@app.route('/analyze', methods=['POST'])
def analyze():
    data = request.get_json(force=True) or {}
    text = data.get('text', '')
    tokens = tokenize(text)
    counts = Counter(tokens)
    total = len(tokens)
    unique = len(counts)
    top = counts.most_common(12)
    return jsonify({
        'totalWords': total,
        'uniqueWords': unique,
        'counts': dict(counts),
        'top': [[k, v] for k, v in top]
    })


if __name__ == '__main__':
    app.run(host='0.0.0.0', port=5000, debug=False)
