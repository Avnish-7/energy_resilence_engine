# India Energy Resilience & Supply Chain Contingency Engine (IERE)

**Hackathon Track:** AI-Driven Energy Supply Chain Resilience for Import-Dependent Economies
**Theme:** Supply Chain Intelligence, Energy Security and Geopolitical Risk

---

## Overview

India imports approximately **85–88%** of its domestic crude oil consumption (~5.20 Million Barrels Per Day), with a large share transiting high-risk maritime chokepoints — primarily the **Strait of Hormuz** and the **Bab-el-Mandeb / Red Sea Corridor**.

**IERE** is a decision-intelligence and simulation engine that:

- Simulates real-time geopolitical chokepoint disruptions (blockades, capacity curtailments, forced rerouting)
- Uses an **AI-powered Geopolitical Risk Intelligence Agent** to score corridor risk from real-world headline text
- Runs **Multi-Criteria Decision Analysis (MCDA)** to rank alternative global suppliers
- Performs **Greedy Procurement Allocation** within each supplier's spare capacity
- Forecasts the depletion runway of India's **Strategic Petroleum Reserve (SPR)**

---

## Architecture

```
┌──────────────────────┐   fetches   ┌────────────────────┐
│   risk_agent.py        │ ──────────▶ │  Google News RSS    │
│  (headline fetch +     │ ◀────────── │  (live headlines)   │
│   Gemini LLM scoring)  │             └────────────────────┘
└──────────────────────┘
          │
          │ writes
          ▼
┌──────────────────────┐   reads    ┌──────────────────────┐
│   risk_scores.txt      │ ─────────▶ │      main.cpp          │
│ corridor|score|reason  │            │  (C++ simulation)      │
└──────────────────────┘            └──────────────────────┘
                                       Loads AI scores at
                                       startup, overrides
                                       static risk_factor,
                                       runs MCDA + greedy
                                       allocation + SPR
                                       runway calculation
```

The two programs are decoupled by design — the Python agent and the C++ engine
never talk to each other directly. This keeps the core simulation engine free
of any network/API dependency, so it still runs (using fallback risk values)
even if the news fetch or the AI call fails, or there's no internet access at
demo time.

---

## AI Component: Geopolitical Risk Intelligence Agent

`risk_agent.py` performs two steps per maritime corridor:

1. **Live headline fetch** — queries Google News RSS (no API key required) for
   recent articles matching a corridor-specific search term (e.g. "Strait of
   Hormuz oil tanker"), and extracts the article titles.
2. **AI risk scoring** — sends those real, current headlines to Google's
   Gemini model with a calibration prompt, and asks it to return a risk score
   (0.0–1.0) with a one-line justification.

That score replaces the static, hardcoded `risk_factor` values in the C++
engine's supplier data, so the MCDA utility function and SPR runway forecast
are driven by an actual AI judgment over real-world news rather than a number
a developer typed in.

**Reliability safeguards:** if the live news fetch fails (no internet, feed
format change, etc.), the agent automatically falls back to a small curated
set of headlines so the pipeline — and your demo — never breaks. Similarly,
if the Gemini call fails, each corridor falls back to a neutral default score
rather than crashing.

---

## Tech Stack

| Layer             | Technology                                                       |
| ----------------- | ---------------------------------------------------------------- |
| Simulation engine | C++17, STL (`vector`, `pair`, `sort`), `<iomanip>` formatted I/O |
| AI risk scoring   | Python 3, Google Gemini API (`google-genai` SDK)                 |
| Config / secrets  | `python-dotenv`, `.env` (not committed)                          |

---

## Project Structure

```
.
├── main.cpp              # Core simulation engine (MCDA, greedy allocation, SPR runway)
├── risk_agent.py          # Calls Gemini, writes risk_scores.txt
├── risk_scores.txt        # Generated at runtime — AI risk scores (not committed)
├── .env                   # Your API key (never committed — see .gitignore)
├── .gitignore
└── README.md
```

---

## Setup & Run Instructions

### Prerequisites

- A C++ compiler supporting C++17 (`g++`, `clang++`, or MSVC)
- Python 3.8+
- A free Gemini API key from [aistudio.google.com/apikey](https://aistudio.google.com/apikey)

### 1. Clone the repository

```bash
git clone https://github.com/your-username/india-energy-resilience.git
cd india-energy-resilience
```

### 2. Configure your API key

Create a file named `.env` in the project root:

```
GEMINI_API_KEY=your_actual_key_here
```

### 3. Install Python dependencies

```bash
pip install google-genai python-dotenv requests
```

(`requests` is used for both the Gemini calls and the live news fetch.)

### 4. Run the AI risk-scoring agent

```bash
python risk_agent.py
```

This fetches live headlines per corridor from Google News RSS, sends them to
Gemini for scoring, and writes `risk_scores.txt`.

### 5. Compile the C++ engine

```bash
g++ -O2 -std=c++17 main.cpp -o energy_resilience_engine
```

### 6. Run the engine

```bash
# Linux / macOS
./energy_resilience_engine

# Windows
.\energy_resilience_engine.exe
```

The engine will report whether it successfully loaded live AI-generated risk
scores, display the baseline supply matrix, and let you simulate disruption
scenarios (Hormuz blockade, Red Sea disruption, or a combined crisis).

---

## Future Work

- Add additional maritime corridors and supplier sources beyond the current
  baseline set
- Extend the Adaptive Procurement Orchestrator with a geospatial digital twin
  for continuous what-if analysis
- Add a Strategic Reserve Optimisation Agent to model optimal drawdown
  schedules against multi-day supply-gap forecasts
- Move from on-demand headline fetch to a scheduled background refresh, and
  add a maritime/shipping-specific data source alongside general news
