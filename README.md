# MPI MapReduce (front-end demo + optional backend)

This repository contains a small interactive demo of an MPI-style MapReduce pipeline (visual simulation) and a lightweight optional text analysis backend. The frontend is a single static HTML file with controls, a faux terminal, and a results panel. The backend is a minimal Flask server that exposes a `POST /analyze` endpoint for word-count analysis.

## Two concise prompts

### What I want (clear, actionable prompt)

- Purpose: Let a user paste arbitrary text and get an immediate, accurate word-count analysis without breaking the existing MPI MapReduce simulation UI.
- Primary user flow: paste text → click Analyze Text → show results in the existing Results panel (Total Words, Unique Words, Top N words with counts and relative bars). Results must be easy to read and copy.
- Behavior requirements:
  - Default mode: local-only analysis (works offline in the browser).
  - Optional mode: “Server” mode that POSTs JSON `{text: "..."}` to `/analyze` on port `5000`; if server selected and unreachable, show a single non-blocking notice and fallback to local analysis.
  - Never interfere with the `RUN ›` simulation or its terminal messages.
  - Tokenization: Unicode-friendly with a sensible ASCII fallback.
  - Performance: instant for small inputs; server timeout ≈ 5–8s.
- Acceptance criteria:
  - Pasting sample text and pressing Analyze shows correct totals and top-10 list.
  - Server mode produces identical UI output when available; otherwise it falls back cleanly.

### What this website is and what working it does (site description & runtime behavior)

- High-level description: An interactive demo of an MPI-style MapReduce pipeline with a faux terminal to illustrate master/worker messaging, plus a small utility to analyze arbitrary text (word count).
- Pages/components:
  - `frontend/index_clean.html`: the demo UI, controls, terminal, and custom-input card.
  - `backend/server.py`: optional Flask analysis server exposing `POST /analyze`.
  - `backend/requirements.txt`: server dependencies.
- Runtime details:
  - Serve the frontend over HTTP (e.g., `python -m http.server`) to use Server mode.
  - The server returns JSON `{ totalWords, uniqueWords, counts, top }`.
  - Tokenization uses Unicode-aware regex with an ASCII fallback.
- Developer expectations:
  - Keep simulation code separate from text-analysis code.
  - Provide README-run instructions and keep `backend/requirements.txt` accurate.

## Quick run (frontend + optional server)

Start the optional backend (recommended if you want server-mode analysis):

```powershell
cd backend
python -m venv .venv
.\.venv\Scripts\Activate.ps1
pip install -r requirements.txt
python server.py
```

Serve the frontend (required for server mode to work):

```powershell
cd frontend
python -m http.server 8000
# open http://127.0.0.1:8000/index_clean.html
```

## Commit & push everything to your GitHub repository

Run these commands from the repository root to push all files to the remote you created (replace the remote URL with your repository URL):

```powershell
git init
git add .
git commit -m "Initial commit: frontend demo + optional Flask backend"
git branch -M main
git remote add origin https://github.com/AbdullahMushtaq67/MPI.git
git push -u origin main
```

If your repo already has a `main` branch on GitHub, `git push -u origin main` will upload your local work. If you encounter authentication prompts, follow GitHub's instructions (PAT or SSH) for pushing.

---

Files of interest:

- `frontend/index_clean.html` — main UI
- `backend/server.py` — optional Flask `/analyze` endpoint
- `backend/requirements.txt` — server deps

If you want, I can also add a `LICENSE` and minimal `.gitignore` (Python, VSCode, venv) and then provide a single command to commit and push. Tell me whether you want MIT or another license.
