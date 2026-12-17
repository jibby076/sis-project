# Student Information System

A C++ command-line application that manages student records in a PostgreSQL
database. The application and the database run in two Docker containers on a
private Docker network and are started with Bash scripts (no Docker Compose).

This is my individual System Programming term project.

- **GitHub:** https://github.com/jibby076/sis-project
- **Docker Hub (public image):** https://hub.docker.com/r/muhammadjibreeladam/sis-project-app
  - Pull it with: `docker pull muhammadjibreeladam/sis-project-app:v1.0`

## Features

- Add, list, update and delete student records (full CRUD) with libpqxx
- Every database operation runs in a transaction (commit on success, rollback on failure)
- All SQL uses query parameters, so user input can never change the SQL text
- Input validation before anything reaches the database
- Error handling with clear messages and exit codes
- Timestamped log file (INFO, WARN, ERROR)
- 18 automated tests (10 unit, 8 integration) and a GitHub Actions CI pipeline

## Architecture

```
                 Docker network: sis-network (private bridge)
        +------------------------------------------------------+
        |                                                      |
        |   sis-app                       sis-postgres         |
        |   C++ CLI (libpqxx)  ------->   postgres:latest      |
        |   image built from Dockerfile       |                |
        +------------------------------------|-----------------+
                                             |
                                   named volume: sis-pgdata
                                   (data survives stop/start)
```

The application container finds the database by its container name
(`sis-postgres`). All names and the database password come from the `.env`
file, so nothing secret is stored in the code or in the image.

## Quick start

Requirements: Ubuntu (or WSL2), Docker, Git. Details are in [INSTALL.md](INSTALL.md).

```bash
git clone git@github.com:jibby076/sis-project.git
cd sis-project
cp .env.example .env        # then set POSTGRES_PASSWORD in .env
./scripts/start.sh
./sis add --id 1001 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu
./sis list
```

All commands are explained in [MANUAL.md](MANUAL.md).

## Project structure

| Path | Purpose |
|---|---|
| `src/`, `include/` | C++ source: CLI, validation, repository (SQL), database, logger |
| `tests/tests.cpp` | Unit and integration tests |
| `Dockerfile` | Multi-stage build of the application image |
| `scripts/start.sh` | Create network and volume, start PostgreSQL, wait for it, start the app |
| `scripts/stop.sh` | Remove the containers and network, keep the data |
| `scripts/reset.sh` | Remove everything including the data volume (asks first) |
| `scripts/status.sh` | Show containers, network, volume and database health |
| `scripts/push.sh` | Build the image and push it to Docker Hub |
| `scripts/test.sh` | Run the tests inside the application container |
| `sis` | Wrapper that runs the CLI inside the application container |
| `.env.example` | Template for the settings file |
| `.github/workflows/ci.yml` | GitHub Actions pipeline |

## Tests and CI

```bash
./scripts/test.sh              # all 18 tests, inside the container
./scripts/test.sh unit         # only unit tests (no database needed)
./scripts/test.sh integration  # only tests that use the database
```

The CI pipeline (GitHub Actions) builds the code, runs the unit and
integration tests against a PostgreSQL service, lints the Bash scripts with
ShellCheck and builds the Docker image.

## Technology

C++17, CMake, libpqxx, PostgreSQL (official image), Docker, Bash, GitHub Actions.

## License

MIT, see [LICENSE](LICENSE).

## Author

Muhammad Jibreel Adam (GitHub: jibby076)
