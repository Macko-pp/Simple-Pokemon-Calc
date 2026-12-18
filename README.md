# PokeCalc

**PokeCalc** is a very simplifed pokemon damage calculator. It looks up base stats and types from a local CSV database (`pokedex.csv`) sourced from [here](https://docs.google.com/spreadsheets/d/1AsmN3O5LqpsinJ_snp6OJmUyjRATXuJy/edit?usp=sharing&ouid=106229504043208350426&rtpof=true&sd=true) and computes the maximum-roll damage dealt by a move (at Level 100, 0 IV/EV, neutral nature), factoring in STAB (Same-Type Attack Bonus) and type effectiveness.

---

## Project Structure & Component Roles

| File | Role & Importance |
| :--- | :--- |
| **`pokecalc.c`** | **Core Application Logic.** Implements the 18×18 Pokémon type effectiveness chart, effective stat formulas (including the Shedinja 1 HP edge case), damage calculation matching Pokémon Showdown rounding rules, CLI argument validation, and CSV lookup integration. |
| **`csvparser.c` / `csvparser.h`** | **CSV Parsing Library.** A lightweight C library (sourced from [`cccsvparser`](https://sourceforge.net/projects/cccsvparser/)) used to stream and parse `pokedex.csv` without external dependencies. It handles headers, quoted fields, and memory management cleanly. |
| **`pokedex.csv`** | **Data Source.** sourced from [here](https://docs.google.com/spreadsheets/d/1AsmN3O5LqpsinJ_snp6OJmUyjRATXuJy/edit?usp=sharing&ouid=106229504043208350426&rtpof=true&sd=true). Contains National Dex numbers, Pokémon names, base stats (`HP`, `Atk`, `Def`, `SpA`, `SpD`, `Spe`), and primary/secondary types (`Type I`, `Type II`). Embedded directly into the final container image so the binary runs self-contained. |
| **`Dockerfile`** | **Container Build & Security.** Uses a **multi-stage build**: Stage 1 (`gcc:14.2`) statically compiles `pokecalc.c` and `csvparser.c`. Stage 2 (`scratch`) copies only the static binary and `pokedex.csv`, keeping the image tiny and attack surface minimal. Runs as non-root user `65534:65534` (`nobody`). |
| **`Job.yaml`** | **Kubernetes One-Off Execution.** Defines a `batch/v1` `Job` (`pokecalc-job`) that runs a single damage calculation pod and exits (`restartPolicy: Never`, `backoffLimit: 0`). Enforces non-root security context and strict CPU/memory requests and limits. |
| **`CronJob.yaml`** | **Kubernetes Scheduled Execution.** Defines a `batch/v1` `CronJob` (`pokecalc-cron`) that runs the calculation automatically on a schedule (`*/10 * * * *`, every 10 minutes). Manages history limits (`successfulJobsHistoryLimit: 3`, `failedJobsHistoryLimit: 1`) so old pods don't accumulate. |
| **`test_pokecalc.c`** | **Unit Tests.** Directly includes `pokecalc.c` (with `main` renamed) and uses `assert` to verify type indexing, dual-type effectiveness, stat formulas, damage ordering, HP percentage math, CSV parsing edge cases, and CLI validation. |
| **`test.sh`** | **End-to-End (E2E) Container Tests.** Shell script that runs the built Docker image against normal, edge (immunities, Shedinja), and invalid inputs, checking both printed stdout and exit codes. Ideal for CI/CD pipelines. |

---

## How to Run

### 1. Run Locally (with GCC)

Compile and run the binary directly in the project directory (ensuring `pokedex.csv` is in the same folder):

```bash
gcc pokecalc.c csvparser.c -o pokecalc
./pokecalc <attacker> <defender> <move_bp> <move_type> <move_category>
```

**Example:**
```bash
./pokecalc Ceruledge Armarouge 90 Fire Physical
# Output:
# Ceruledge Dealt 25.7% (72) of Armarouge's Effective HP (280)
```

---

### 2. Run with Docker

**Build the image:**
```bash
docker build -t pokecalc:1.0 .
```

**Run a calculation:**
```bash
docker run --rm pokecalc:1.0 Ceruledge Armarouge 90 Fire Physical
```


---

### 3. Run Unit Tests

Compile and execute `test_pokecalc.c`:

```bash
gcc test_pokecalc.c csvparser.c -lm -o test_pokecalc
./test_pokecalc
```


---

### 4. Run on Kubernetes (Minikube)

**Load the local image into Minikube:**
```bash
minikube image load pokecalc:1.0
```

#### One-Off Job (`Job.yaml`)
```bash
# Apply the Job
kubectl apply -f Job.yaml

# Check status and logs
kubectl get jobs -l app=pokecalc
kubectl logs job/pokecalc-job

# Clean up
kubectl delete -f Job.yaml
```

#### Scheduled CronJob (`CronJob.yaml`)
```bash
# Apply the CronJob (runs every 10 minutes)
kubectl apply -f CronJob.yaml

# Watch created Jobs and Pods
kubectl get cronjob pokecalc-cron
kubectl get jobs -l app=pokecalc

# Clean up
kubectl delete -f CronJob.yaml
```

---

## CLI Usage & Validation

```text
Usage: ./pokecalc <pokemon1_name> <pokemon2_name> <move_bp> <move_type> <move_category>
```

* **`pokemon1_name` / `pokemon2_name`**: Case-insensitive Pokémon names present in `pokedex.csv`.
* **`move_bp`**: Positive integer representing the move's Base Power.
* **`move_type`**: One of the 18 standard Pokémon types (`Normal`, `Fire`, `Water`, etc.).
* **`move_category`**: `Physical`, `Special`, or `Status` (Status moves deal `0` damage).

If any argument is invalid or a Pokémon is not found, the program prints an error to `stderr` and exits with code `1`.
