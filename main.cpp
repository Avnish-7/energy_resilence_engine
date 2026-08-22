#include <bits/stdc++.h>
using namespace std;

// Structure to model an international crude supplier/corridor
struct Supplier
{
    string name;
    double current_supply_mbpd; // Million Barrels Per Day (Baseline export volume)
    double max_capacity_mbpd;   // Maximum production/shipping limit
    double baseline_price_usd;  // Cost per barrel in USD
    double transit_days;        // Shipping transit duration in days
    double risk_factor;         // Normalized risk index (0.0 = Safe, 1.0 = High Vulnerability)
    bool passes_hormuz;         // Maritime transit flag: Strait of Hormuz
    bool passes_red_sea;        // Maritime transit flag: Bab-el-Mandeb / Red Sea
};

// Structure to record dynamic optimization actions
struct ProcurementAction
{
    string supplier_name;
    double allocated_volume_mbpd;
    double landed_cost_usd;
    double total_transit_days;
};

class EnergyResilienceEngine
{
private:
    vector<Supplier> suppliers;
    double national_demand_mbpd;
    double strategic_reserve_mb; // In million barrels
    double initial_reserve_mb;
    map<string, double> ai_risk_scores;
    map<string, string> ai_risk_justification;
    bool ai_scores_loaded = false;

public:
    EnergyResilienceEngine()
    {
        // India's approx crude consumption: 5.2 MBPD (~88% import dependency)
        national_demand_mbpd = 5.20;

        // Baseline strategic reserve covers ~9.5 days of national consumption
        strategic_reserve_mb = 9.50 * national_demand_mbpd; // 49.4 Million Barrels
        initial_reserve_mb = strategic_reserve_mb;

        // Populate baseline supplier matrix
        suppliers = {
            {"Middle East (Iraq/Saudi)", 2.40, 3.00, 75.0, 4.0, 0.85, true, false},
            {"Russia (Urals/Siberian)", 1.80, 2.50, 68.0, 24.0, 0.40, false, false},
            {"West Africa (Nigeria/Angola)", 0.60, 1.20, 80.0, 18.0, 0.30, false, true},
            {"USA (WTI Midland)", 0.40, 1.00, 82.0, 30.0, 0.15, false, false}};

        load_ai_risk_scores();
    }

    void load_ai_risk_scores()
    {
        ifstream file("risk_scores.txt");
        if (!file.is_open())
        {
            cout << "[INFO] risk_scores.txt not found -- using baseline static risk factors.\n";
            return;
        }
        string line;
        while (getline(file, line))
        {
            stringstream ss(line);
            string corridor, score_str, justification;
            getline(ss, corridor, '|');
            getline(ss, score_str, '|');
            getline(ss, justification, '|');
            if (!corridor.empty() && !score_str.empty())
            {
                ai_risk_scores[corridor] = stod(score_str);
                ai_risk_justification[corridor] = justification;
            }
        }
        if (!ai_risk_scores.empty())
        {
            ai_scores_loaded = true;
            cout << "[INFO] Loaded live AI-generated risk scores from Geopolitical Risk Intelligence Agent.\n";
            for (const auto &kv : ai_risk_justification)
            {
                cout << "   -> " << kv.first << ": " << kv.second << "\n";
            }

            // Apply AI scores over the static baseline risk_factor values
            for (auto &s : suppliers)
            {
                if (s.passes_hormuz && ai_risk_scores.count("Hormuz"))
                {
                    s.risk_factor = ai_risk_scores["Hormuz"];
                }
                if (s.passes_red_sea && ai_risk_scores.count("RedSea"))
                {
                    s.risk_factor = ai_risk_scores["RedSea"];
                }
            }
        }
    }

    void display_baseline_matrix() const
    {
        cout << "\n========================================================================================\n";
        cout << "                 INDIA ENERGY SUPPLY CHAIN: BASELINE OPERATIONAL MATRIX                 \n";
        cout << "========================================================================================\n";
        cout << " National Daily Demand  : " << national_demand_mbpd << " MBPD\n";
        cout << " Strategic Reserve (SPR): " << strategic_reserve_mb << " Million Barrels (Cover: 9.5 Days)\n";
        cout << "----------------------------------------------------------------------------------------\n";
        cout << left
             << setw(30) << "Supplier / Corridor"
             << setw(14) << "Supply(MBPD)"
             << setw(14) << "Max(MBPD)"
             << setw(12) << "Transit"
             << setw(10) << "Price($)"
             << setw(8) << "Risk"
             << "Chokepoint" << "\n";
        cout << "----------------------------------------------------------------------------------------\n";

        cout << fixed << setprecision(2);
        for (const auto &s : suppliers)
        {
            string chokepoint = "Open Ocean";
            if (s.passes_hormuz)
                chokepoint = "Strait of Hormuz";
            else if (s.passes_red_sea)
                chokepoint = "Red Sea Corridor";

            cout << left
                 << setw(30) << s.name
                 << setw(14) << s.current_supply_mbpd
                 << setw(14) << s.max_capacity_mbpd
                 << setw(12) << (to_string((int)s.transit_days) + " days")
                 << setw(10) << s.baseline_price_usd
                 << setw(8) << s.risk_factor
                 << chokepoint << "\n";
        }
        cout << "========================================================================================\n";
    }

    void run_simulation_scenario(int scenario_id)
    {
        vector<Supplier> dynamic_suppliers = suppliers;
        double direct_supply_deficit = 0.0;
        string scenario_name = "";

        switch (scenario_id)
        {
        case 1:
            scenario_name = "Strait of Hormuz 100% Blockade";
            for (auto &s : dynamic_suppliers)
            {
                if (s.passes_hormuz)
                {
                    direct_supply_deficit += s.current_supply_mbpd;
                    s.current_supply_mbpd = 0.0;
                }
            }
            break;

        case 2:
            scenario_name = "Red Sea Shipping Disruption (Rerouting via Cape of Good Hope)";
            for (auto &s : dynamic_suppliers)
            {
                if (s.passes_red_sea)
                {
                    s.transit_days += 14.0;       // Extended transit via Southern Africa
                    s.baseline_price_usd += 12.0; // Increased freight and war-risk insurance
                    s.risk_factor = 0.60;
                }
            }
            break;

        case 3:
            scenario_name = "Combined Crisis (Hormuz 50% Interruption + Red Sea Closure)";
            for (auto &s : dynamic_suppliers)
            {
                if (s.passes_hormuz)
                {
                    direct_supply_deficit += (s.current_supply_mbpd * 0.50);
                    s.current_supply_mbpd *= 0.50;
                }
                if (s.passes_red_sea)
                {
                    s.transit_days += 14.0;
                    s.baseline_price_usd += 12.0;
                    s.risk_factor = 0.60;
                }
            }
            break;

        default:
            cout << "[ERROR] Invalid scenario ID.\n";
            return;
        }

        cout << "\n========================================================================================\n";
        cout << " [CRISIS DETECTED] ACTIVATING CONTINGENCY SIMULATION: " << scenario_name << "\n";
        cout << "========================================================================================\n";
        cout << " Immediate Supply Shortfall: " << fixed << setprecision(2)
             << direct_supply_deficit << " MBPD\n\n";

        // Multi-Criteria Decision Analysis (MCDA) Scoring
        // Effective Landed Cost = Base Price + (Transit Days * 0.40) + (Risk Factor * 20.00)
        vector<pair<double, int>> ranked_indices;
        for (size_t i = 0; i < dynamic_suppliers.size(); ++i)
        {
            // Exclude completely blocked routes
            if (scenario_id == 1 && dynamic_suppliers[i].passes_hormuz)
                continue;

            double score = dynamic_suppliers[i].baseline_price_usd + (dynamic_suppliers[i].transit_days * 0.40) + (dynamic_suppliers[i].risk_factor * 20.00);
            ranked_indices.push_back({score, (int)i});
        }

        sort(ranked_indices.begin(), ranked_indices.end());

        // Greedy Allocation Engine
        cout << "--- ADAPTIVE PROCUREMENT ORCHESTRATOR DECISIONS ---\n";
        vector<ProcurementAction> actions;
        double remaining_deficit = direct_supply_deficit;

        for (const auto &pair : ranked_indices)
        {
            int idx = pair.second;
            double spare_capacity = dynamic_suppliers[idx].max_capacity_mbpd - dynamic_suppliers[idx].current_supply_mbpd;

            if (spare_capacity > 0.0 && remaining_deficit > 0.0)
            {
                double allocated = min(spare_capacity, remaining_deficit);
                remaining_deficit -= allocated;
                dynamic_suppliers[idx].current_supply_mbpd += allocated;

                actions.push_back({dynamic_suppliers[idx].name,
                                   allocated,
                                   dynamic_suppliers[idx].baseline_price_usd,
                                   dynamic_suppliers[idx].transit_days});
            }
        }

        if (actions.empty() && direct_supply_deficit > 0.0)
        {
            cout << " No alternative maritime suppliers with available spare capacity.\n";
        }
        else
        {
            for (const auto &action : actions)
            {
                cout << " [+] REROUTE DIRECTIVE: Procured +" << action.allocated_volume_mbpd
                     << " MBPD from " << action.supplier_name
                     << " | Landed Price: $" << action.landed_cost_usd << "/bbl"
                     << " | Est. Transit: " << (int)action.total_transit_days << " days\n";
            }
        }

        // Strategic Petroleum Reserve (SPR) Optimization
        cout << "\n--- STRATEGIC PETROLEUM RESERVE (SPR) DRAWDOWN REPORT ---\n";
        if (remaining_deficit > 0.0)
        {
            double drawdown_days = strategic_reserve_mb / remaining_deficit;
            cout << " [STATUS] UNRESOLVED SUPPLY GAP : " << remaining_deficit << " MBPD\n";
            cout << " [ACTION] INITIATING EMERGENCY DRAWDOWN FROM UNDERGROUND SPR CAVERNS\n";
            cout << " [METRIC] Estimated Strategic Buffer Runway: "
                 << fixed << setprecision(1) << drawdown_days << " Days remaining\n";
        }
        else
        {
            cout << " [STATUS] OPTIMAL STABILITY: Shortfall fully mitigated via secondary supply corridors.\n";
            cout << " [ACTION] SPR Drawdown not required. National reserves preserved at 100% capacity.\n";
        }
        cout << "========================================================================================\n\n";
    }
};

int main()
{
    EnergyResilienceEngine engine;
    int choice = 0;

    while (true)
    {
        engine.display_baseline_matrix();
        cout << "\nSELECT DISRUPTION SCENARIO TO SIMULATE:\n";
        cout << " 1. Complete Blockade of Strait of Hormuz (100% shutdown of ME corridor)\n";
        cout << " 2. Red Sea Maritime Hostilities (Extended transit + freight cost surge)\n";
        cout << " 3. Combined Multi-Corridor Crisis (50% Hormuz reduction + Red Sea diversion)\n";
        cout << " 4. Exit Simulation Engine\n";
        cout << " Enter selection (1-4): ";

        if (!(cin >> choice))
        {
            cout << "Invalid input format. Exiting.\n";
            break;
        }

        if (choice == 4)
        {
            cout << "Terminating simulation runtime.\n";
            break;
        }
        else if (choice >= 1 && choice <= 3)
        {
            engine.run_simulation_scenario(choice);
        }
        else
        {
            cout << "\n[!] Invalid choice. Please select an option between 1 and 4.\n";
        }
    }

    return 0;
}