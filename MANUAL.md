# User Manual

Start the system first (see [INSTALL.md](INSTALL.md)):

```bash
./scripts/start.sh
```

Then use the `./sis` command. It runs the application inside its container.

## Commands

### Add a student

```bash
./sis add --id 1001 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu
```

```
Student 1001 added.
```

All five options are required.

### List all students

```bash
./sis list
```

```
ID         NAME   SURNAME  DEPARTMENT            EMAIL
1001       Ali    Yilmaz   CSE                   ali@school.edu
1002       Şeyma  Kaya     Computer Engineering  seyma@school.edu
2 student(s).
```

### Update a student

Give the ID and at least one field to change. Fields you leave out stay as they are.

```bash
./sis update --id 1001 --email ali.yilmaz@school.edu
./sis update --id 1001 --name Ali --dept "Computer Engineering"
```

```
Student 1001 updated.
```

The whole update is one transaction. If one change fails (for example the
email is already used), none of the changes are applied.

### Delete a student

```bash
./sis delete --id 1001
```

```
Student 1001 deleted.
```

### Help

```bash
./sis help
```

## Input rules

| Option | Rule |
|---|---|
| `--id` | Digits only, from 1 to 2147483647. Must be unique |
| `--name`, `--surname` | 1 to 50 characters: letters (including Turkish letters), spaces, hyphens, apostrophes. Must start and end with a letter |
| `--dept` | 2 to 50 characters: letters, digits, spaces, hyphens, `&`. Must start with a letter |
| `--email` | At most 100 characters, one `@`, a domain with a dot, no spaces. Must be unique |

Values with spaces need quotes, for example `--dept "Computer Engineering"`.

## Messages and exit codes

| Exit code | Meaning | Example message |
|---|---|---|
| 0 | Success | `Student 1001 added.` |
| 1 | Database or lookup problem | `Error: a student with ID 1001 already exists.` |
| 1 | | `Error: that email is already used by another student.` |
| 1 | | `Error: no student with ID 9999.` |
| 1 | | `Database error: could not translate host name ...` |
| 2 | Invalid input or usage | `Error: ID must contain digits only.` |
| 2 | | `Error: Missing required option --surname.` |
| 2 | | `Error: Unknown option '--foo'.` |
| 2 | | `Error: unknown command 'frobnicate'.` |

Invalid input is rejected before the database is contacted.

## Log file

Every operation and every error is written with a timestamp to
`/tmp/sis.log` inside the application container:

```bash
docker exec sis-app cat /tmp/sis.log
```

```
2026-12-17 00:18:50 [INFO] Added student id=1001
2026-12-17 00:18:50 [WARN] Add rejected for id=1001 (duplicate id)
2026-12-17 00:18:50 [WARN] Update rolled back for id=1002 (duplicate email)
2026-12-17 00:18:50 [WARN] Invalid input: ID must contain digits only.
```

The log file is removed together with the container (`stop.sh`, `reset.sh`).
The students themselves are kept in the data volume.

## Scripts

| Script | What it does |
|---|---|
| `./scripts/start.sh` | Creates the network and volume, starts PostgreSQL, waits with `pg_isready`, builds and starts the application. Safe to run repeatedly |
| `./scripts/stop.sh` | Removes the containers and the network. Students are kept |
| `./scripts/reset.sh` | Removes containers, network and the data volume. Asks for confirmation; `-y` skips the question |
| `./scripts/status.sh` | Shows the containers, network, volume and database state |
| `./scripts/push.sh [version]` | Builds the image and pushes `latest` to Docker Hub. With a version (for example `v1.0`) it pushes that tag too |
| `./scripts/test.sh [unit\|integration]` | Runs the tests inside the application container |

All scripts read their settings from `.env`.

## Tests

```bash
./scripts/test.sh
```

```
[PASS] unit_id_accepts_valid_numbers
...
[PASS] integration_failed_update_is_rolled_back
18 passed, 0 failed
```

The integration tests use the real database but only touch rows with an ID of
2000000000 or higher, and they clean up after themselves.
