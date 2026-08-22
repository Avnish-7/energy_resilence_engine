import os
import requests
import xml.etree.ElementTree as ET
from dotenv import load_dotenv
from google import genai

load_dotenv()

API_KEY = os.environ.get("GEMINI_API_KEY", "")
MODEL = "gemini-3.5-flash-lite"

# Search terms used to pull live headlines per corridor via Google News RSS
# (no API key needed, no signup required)

SEARCH_QUERIES = {
    "Hormuz": "Strait of Hormuz oil tanker",
    "RedSea": "Red Sea shipping attack Houthi",
}

# Static fallback headlines -- used only if the live fetch fails
# (no internet, RSS format change, etc.) so the demo never breaks.
FALLBACK_HEADLINES = {
    "Hormuz": [
        "Iran seizes second oil tanker near Strait of Hormuz, threatens full closure of waterway",
        "US deploys additional carrier strike group to Persian Gulf amid direct military threats",
        "Lloyd's of London designates Strait of Hormuz highest-tier war-risk zone, premiums triple",
    ],
    "RedSea": [
        "Houthi forces claim missile intercepted by naval escort in Red Sea, no vessel damage reported",
        "Shipping traffic through Bab-el-Mandeb remains steady with naval escorts in place",
        "Some carriers resume Red Sea transit citing improved security coordination",
    ],
}


def fetch_live_headlines(query, max_headlines=4):
    """Fetch recent headlines from Google News RSS -- free, no API key needed."""
    url = (
        "https://news.google.com/rss/search?q="
        f"{requests.utils.quote(query)}&hl=en-IN&gl=IN&ceid=IN:en"
    )
    resp = requests.get(url, timeout=10)
    resp.raise_for_status()
    root = ET.fromstring(resp.content)
    titles = [item.find("title").text for item in root.findall(".//item")]
    return titles[:max_headlines]


def get_headlines(corridor):
    query = SEARCH_QUERIES[corridor]
    try:
        headlines = fetch_live_headlines(query)
        if headlines:
            print(f"[LIVE NEWS] {corridor}: fetched {len(headlines)} live headlines")
            return headlines
        raise ValueError("No headlines returned")
    except Exception as e:
        print(f"[WARN] {corridor}: live news fetch failed ({e}). Using fallback headlines.")
        return FALLBACK_HEADLINES[corridor]

PROMPT_TEMPLATE = """You are a geopolitical risk analyst for an energy supply chain system.
Given these recent headlines about the {corridor} maritime corridor:
{headlines}

Score the CURRENT disruption risk for this specific corridor based only on the
severity of these headlines. Do not default to a generic middle-high score --
calibrate the number precisely to how severe these specific headlines are
relative to a normal, non-crisis shipping corridor (which would score near 0.1-0.2).

Output ONLY one line in this exact format, nothing else, no markdown:
SCORE|<risk_score_between_0_and_1>|<one_line_justification_under_15_words>
"""


def get_risk_score(client, corridor, headlines):
    prompt = PROMPT_TEMPLATE.format(
        corridor=corridor,
        headlines="\n".join(f"- {h}" for h in headlines),
    )
    response = client.models.generate_content(model=MODEL, contents=prompt)
    return response.text.strip()


def main():
    if not API_KEY:
        print("[ERROR] GEMINI_API_KEY not set. Add it to your .env file.")
        return

    client = genai.Client(api_key=API_KEY)

    results = []
    for corridor in SEARCH_QUERIES:
        headlines = get_headlines(corridor)
        try:
            line = get_risk_score(client, corridor, headlines)
            parts = [p.strip() for p in line.split("|")]
            score = float(parts[1])
            justification = parts[2] if len(parts) > 2 else "AI-generated risk score"
            print(f"[LIVE LLM] {corridor}: risk={score:.2f} | {justification}")
        except Exception as e:
            score, justification = 0.5, "Fallback score (LLM call failed)"
            print(f"[WARN] {corridor}: LLM call failed ({e}). Using fallback score.")
        results.append((corridor, score, justification))

    with open("risk_scores.txt", "w") as f:
        for corridor, score, justification in results:
            f.write(f"{corridor}|{score}|{justification}\n")

    print("\nWrote risk_scores.txt -- now run your C++ engine.")


if __name__ == "__main__":
    main()