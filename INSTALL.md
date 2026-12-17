# Installation Guide

This guide sets up the Student Information System on Ubuntu or on Windows
with WSL2 (Ubuntu). You do not need a C++ compiler or PostgreSQL on your
machine: both run inside Docker.

## 1. Requirements

| Tool | Notes |
|---|---|
| Ubuntu 22.04 or newer, or Windows 11 with WSL2 + Ubuntu | Run all commands in the Ubuntu terminal |
| Docker | On Windows, install Docker Desktop and enable WSL integration for Ubuntu (Settings > Resources > WSL Integration) |
| Git | `sudo apt install git` |
| ShellCheck (optional) | `sudo apt install shellcheck`, only to lint the scripts |

Check that Docker works:

```bash
docker run --rm hello-world
```

## 2. Get the project

Keep the project in the Linux file system (for example `~/projects`), not
under `/mnt/c`.

```bash
git clone git@github.com:jibby076/sis-project.git
cd sis-project
```

## 3. Create the settings file

```bash
cp .env.example .env
```

Open `.env` and change:

- `POSTGRES_PASSWORD`: choose your own password
- `APP_IMAGE`: leave as `muhammadjibreeladam/sis-project-app`, or use your own Docker Hub name

`.env` is ignored by Git and must never be committed.

Set the password **before the first start**. PostgreSQL stores it in the data
volume the first time it runs. To change it later, run `./scripts/reset.sh`
first (this deletes the stored students).

## 4. Start the system

```bash
./scripts/start.sh
```

This creates the network and volume, starts PostgreSQL, waits until it is
ready, builds the application image and starts the application container.
The first run takes a few minutes because images are downloaded. The script
is safe to run again at any time.

## 5. Check that it works

```bash
./scripts/status.sh
./scripts/test.sh
./sis list
```

`status.sh` should show both containers as `Up` and the database as
`accepting connections`. `test.sh` should end with `18 passed, 0 failed`.

## 6. Stop or reset

```bash
./scripts/stop.sh     # remove containers and network, keep the data
./scripts/reset.sh    # remove everything including the data (asks first)
```

## Using the published image instead of building

The application image is public on Docker Hub:

```bash
docker pull muhammadjibreeladam/sis-project-app:v1.0
```

## Troubleshooting

| Problem | Fix |
|---|---|
| `Cannot connect to the Docker daemon` or `npipe` error | Docker Desktop is not running. Start it and wait for "Engine running" |
| `docker: command not found` in WSL | Enable Ubuntu under Docker Desktop > Settings > Resources > WSL Integration, then reopen the terminal |
| `.env not found` | Run `cp .env.example .env` |
| `PostgreSQL was not ready after 60 seconds` | Run `docker logs sis-postgres`. If you changed the password after the first start, run `./scripts/reset.sh` and start again |
| `permission denied` when running a script | `chmod +x scripts/*.sh sis` |
| Port or name already in use | Run `./scripts/stop.sh`, then `./scripts/start.sh` |
