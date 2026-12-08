# Student Information System

A C++ command-line application that manages student records in a
PostgreSQL database. The application and the database each run in a
Docker container, orchestrated with Bash scripts (no Docker Compose).

## Features (planned)

- Add, list, update and delete students
- PostgreSQL access through libpqxx with transactions
- Input validation, error handling and logging
- Unit and integration tests
- GitHub Actions CI

## Project structure

| Folder | Purpose |
|---|---|
| `src/` | C++ source files |
| `include/` | C++ header files |
| `scripts/` | Bash scripts: start, stop, reset, status, push |
| `tests/` | Unit and integration tests |
| `.github/workflows/` | CI pipeline |

## Status

Work in progress. See the Issues and Projects tabs for the plan.
