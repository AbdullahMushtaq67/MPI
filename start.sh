#!/bin/bash
python backend/server.py &
python -m http.server 5000 --directory frontend --bind 0.0.0.0
