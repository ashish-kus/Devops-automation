#!/bin/bash
set -e # stop on error

# Get absolute path of the script
SCRIPT_DIR=$(dirname "$(readlink -f "$0")")
PROJECT_ROOT="$SCRIPT_DIR/.."

# 1️⃣ Build C++ core
echo "Building C++ scanner..."
BUILD_DIR="$PROJECT_ROOT/cpp-core/build"
mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"
cmake ..
make

# 2️⃣ Run scanner
echo "Running DockSentry scan..."
REPORT_FILE="$PROJECT_ROOT/docksentry_report.json"
"$BUILD_DIR/docksentry" "$REPORT_FILE"
echo "Scan complete: $REPORT_FILE"

# 3️⃣ Start web dashboard
echo "Starting web dashboard..."
cd "$PROJECT_ROOT/web-dashboard"

# Install dependencies if node_modules missing
if [ ! -d "node_modules" ]; then
  echo "Installing Node.js dependencies..."
  npm install
fi

# Start dashboard in background
echo "Dashboard running at http://localhost:3000"
npm start &
