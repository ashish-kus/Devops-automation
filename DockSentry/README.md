# DockSentry

**DockSentry** is a lightweight Docker security scanner that inspects running containers, evaluates common security risks, and generates a JSON report. A web dashboard allows easy visualization of container security scores and configurations.

---

## Features

- Scans all running Docker containers on the host.
- Evaluates containers for:

  - Privileged mode
  - Root user execution
  - Docker socket mounts
  - Use of `latest` image tags

- Assigns a security **score** for each container (0–100).
- Generates a detailed JSON report.
- Web dashboard for visualizing container security.
- Fully automated workflow via a single script.

---

## Folder Structure

```
DockSentry/
├── bin/
│   └── run_all.sh        # Master automation script
├── cpp-core/             # C++ scanner source code
│   ├── src/
│   ├── include/
│   ├── CMakeLists.txt
│   └── build/
├── docksentry_report.json # Latest scan report
├── web-dashboard/        # Web dashboard code
│   ├── package.json
│   ├── server.js
│   └── static/
├── build.sh              # Optional build helper
```

---

## Prerequisites

- Docker installed on host
- C++17 compatible compiler (`g++`)
- CMake 3.10+
- Node.js 16+ and npm

---

## Installation

1. **Clone the repository**

```bash
git clone <repo_url>
cd DockSentry
```

2. **Install Node.js dependencies for the dashboard**

```bash
cd web-dashboard
npm install
cd ..
```

---

## Usage

Run everything with a single command:

```bash
./bin/run_all.sh
```

What this does:

1. Builds the C++ scanner binary.
2. Runs a scan of all running Docker containers.
3. Generates `docksentry_report.json` in the project root.
4. Starts the web dashboard at `http://localhost:3000`.

---

### JSON Report Example

```json
[
  {
    "container_id": "a1b2c3d4",
    "name": "nginx",
    "privileged": false,
    "runs_as_root": true,
    "docker_sock_mounted": false,
    "uses_latest_tag": true,
    "score": 65,
    "scanned_at": "2025-10-07T12:30:45Z"
  }
]
```

- `score`: 0–100, calculated based on container security risks.

---

## Security Scoring

| Check                   | Penalty |
| ----------------------- | ------- |
| Privileged container    | −50     |
| Runs as root            | −25     |
| Docker socket mounted   | −40     |
| Uses `latest` image tag | −10     |

Score starts at **100** and penalties are subtracted.

---

## Optional: Automate Scans

- Add to cron to scan every 10 minutes:

```bash
crontab -e
```

Add:

```bash
*/10 * * * * /path/to/DockSentry/bin/run_all.sh
```

---

## Contributing

- Fix issues, improve scoring rules, or enhance the dashboard.
- Open a PR or issue.
