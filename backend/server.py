from flask import Flask, request, jsonify
from collections import Counter
import re

try:
    # Optional: use regex with Unicode support
    TOKEN_RE = re.compile(r"\p{L}[\p{L}'-]*", re.UNICODE)
except re.error:
    TOKEN_RE = re.compile(r"[A-Za-zÀ-ÖØ-öø-ÿ0-9_'’-]+")

app = Flask(__name__)


def tokenize(text):
    text = text.lower()
    try:
        return TOKEN_RE.findall(text)
    except Exception:
        return re.findall(r"[A-Za-z0-9_'’-]+", text)


@app.route('/analyze', methods=['POST'])
def analyze():
    data = request.get_json(force=True) or {}
    text = data.get('text', '')
    tokens = tokenize(text)
    counts = Counter(tokens)
    total = len(tokens)
    unique = len(counts)
    top = counts.most_common(12)
    # return JSON-friendly structures
    return jsonify({
        'totalWords': total,
        'uniqueWords': unique,
        'counts': dict(counts),
        'top': [[k, v] for k, v in top]
    })


if __name__ == '__main__':
    # Default to listening on all interfaces for LAN testing
    app.run(host='0.0.0.0', port=5000, debug=False)
