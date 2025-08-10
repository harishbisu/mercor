#include <bits/stdc++.h>

using namespace std;

class ReferralNetwork {
private:
    unordered_map<int, unordered_set<int>> adjacencyList;
    unordered_map<int, int> parentMap;
    unordered_set<int> allUsers;

public:
    bool addReferral(int referrer, int candidate) {
        if (referrer == candidate) return false;
        if (parentMap.count(candidate)) return false;
        if (wouldCreateCycle(referrer, candidate)) return false;

        adjacencyList[referrer].insert(candidate);
        parentMap[candidate] = referrer;
        allUsers.insert(referrer);
        allUsers.insert(candidate);
        return true;
    }

    vector<int> getDirectReferrals(int user) const {
        vector<int> referrals;
        auto it = adjacencyList.find(user);
        if (it != adjacencyList.end()) {
            for (int referral : it->second) referrals.push_back(referral);
        }
        return referrals;
    }

    int getTotalReferralCount(int user) const {
        unordered_set<int> visited;
        queue<int> q;
        q.push(user);
        visited.insert(user);

        while (!q.empty()) {
            int current = q.front();
            q.pop();
            auto it = adjacencyList.find(current);
            if (it != adjacencyList.end()) {
                for (int referral : it->second) {
                    if (!visited.count(referral)) {
                        visited.insert(referral);
                        q.push(referral);
                    }
                }
            }
        }
        return visited.size() - 1;
    }

    vector<pair<int, int>> getTopReferrersByReach(int k) const {
        vector<pair<int, int>> userReach;
        for (int user : allUsers) {
            int reach = getTotalReferralCount(user);
            if (reach > 0) userReach.push_back({user, reach});
        }
        sort(userReach.begin(), userReach.end(),
             [](const auto& a, const auto& b) { return a.second > b.second; });
        if (userReach.size() > k) userReach.resize(k);
        return userReach;
    }

    unordered_set<int> getReachSet(int user) const {
        unordered_set<int> reachSet;
        queue<int> q;
        q.push(user);
        reachSet.insert(user);

        while (!q.empty()) {
            int current = q.front();
            q.pop();
            auto it = adjacencyList.find(current);
            if (it != adjacencyList.end()) {
                for (int referral : it->second) {
                    if (!reachSet.count(referral)) {
                        reachSet.insert(referral);
                        q.push(referral);
                    }
                }
            }
        }
        reachSet.erase(user);
        return reachSet;
    }

    vector<pair<int, int>> getTopByUniqueReach(int k) const {
        vector<pair<int, int>> result;
        unordered_set<int> globalCovered;
        unordered_set<int> availableUsers = allUsers;

        unordered_map<int, unordered_set<int>> reachSets;
        for (int user : allUsers) {
            reachSets[user] = getReachSet(user);
        }

        for (int i = 0; i < k && !availableUsers.empty(); i++) {
            int bestUser = -1, maxNewReach = 0;
            for (int user : availableUsers) {
                int newReach = 0;
                for (int reached : reachSets[user]) {
                    if (!globalCovered.count(reached)) newReach++;
                }
                if (newReach > maxNewReach) {
                    maxNewReach = newReach;
                    bestUser = user;
                }
            }
            if (bestUser == -1 || maxNewReach == 0) break;

            for (int reached : reachSets[bestUser]) globalCovered.insert(reached);
            result.push_back({bestUser, maxNewReach});
            availableUsers.erase(bestUser);
        }
        return result;
    }

    vector<pair<int, double>> getTopByFlowCentrality(int k) const {
        unordered_map<int, unordered_map<int, int>> distances;
        for (int source : allUsers) distances[source] = bfsDistances(source);

        unordered_map<int, int> centralityScores;
        for (int user : allUsers) centralityScores[user] = 0;

        for (int source : allUsers) {
            for (int target : allUsers) {
                if (source == target) continue;
                int sourceDist = distances[source].count(target) ? distances[source][target] : -1;
                if (sourceDist == -1) continue;
                for (int broker : allUsers) {
                    if (broker == source || broker == target) continue;
                    int sourceToBroker = distances[source].count(broker) ? distances[source][broker] : -1;
                    int brokerToTarget = distances[broker].count(target) ? distances[broker][target] : -1;
                    if (sourceToBroker != -1 && brokerToTarget != -1 &&
                        sourceToBroker + brokerToTarget == sourceDist) {
                        centralityScores[broker]++;
                    }
                }
            }
        }

        vector<pair<int, double>> result;
        for (const auto& p : centralityScores) {
            if (p.second > 0) result.push_back({p.first, (double)p.second});
        }
        sort(result.begin(), result.end(),
             [](const auto& a, const auto& b) { return a.second > b.second; });
        if (result.size() > k) result.resize(k);
        return result;
    }

private:
    bool wouldCreateCycle(int referrer, int candidate) const {
        unordered_set<int> visited;
        queue<int> q;
        q.push(candidate);
        visited.insert(candidate);

        while (!q.empty()) {
            int current = q.front();
            q.pop();
            if (current == referrer) return true;
            auto it = adjacencyList.find(current);
            if (it != adjacencyList.end()) {
                for (int next : it->second) {
                    if (!visited.count(next)) {
                        visited.insert(next);
                        q.push(next);
                    }
                }
            }
        }
        return false;
    }

    unordered_map<int, int> bfsDistances(int source) const {
        unordered_map<int, int> distances;
        queue<int> q;
        q.push(source);
        distances[source] = 0;

        while (!q.empty()) {
            int current = q.front();
            q.pop();
            auto it = adjacencyList.find(current);
            if (it != adjacencyList.end()) {
                for (int next : it->second) {
                    if (!distances.count(next)) {
                        distances[next] = distances[current] + 1;
                        q.push(next);
                    }
                }
            }
        }
        return distances;
    }
};

class NetworkGrowthSimulator {
private:
    static constexpr int INITIAL_REFERRERS = 100;
    static constexpr int REFERRAL_CAPACITY = 10;

public:
    static vector<double> simulate(double probability, int days) {
        vector<double> cumulativeReferrals(days, 0.0);
        vector<int> activeReferrers(INITIAL_REFERRERS, REFERRAL_CAPACITY);
        double totalReferrals = 0.0;

        for (int day = 0; day < days; day++) {
            double newReferrals = 0.0;
            vector<int> newActiveReferrers;
            for (int& capacity : activeReferrers) {
                if (capacity > 0) {
                    newReferrals += probability;
                    newActiveReferrers.push_back(REFERRAL_CAPACITY);
                    capacity--;
                }
            }
            activeReferrers.insert(activeReferrers.end(),
                                   newActiveReferrers.begin(),
                                   newActiveReferrers.end());
            activeReferrers.erase(
                remove_if(activeReferrers.begin(), activeReferrers.end(),
                          [](int cap) { return cap <= 0; }),
                activeReferrers.end()
            );
            totalReferrals += newReferrals;
            cumulativeReferrals[day] = totalReferrals;
        }
        return cumulativeReferrals;
    }

    static int daysToTarget(double probability, int targetTotal) {
        if (targetTotal <= 1000) {
            vector<double> results = simulate(probability, targetTotal * 2);
            for (int day = 0; day < results.size(); day++) {
                if (results[day] >= targetTotal) return day + 1;
            }
            return -1;
        }
        int left = 1, right = targetTotal * 2, result = -1;
        while (left <= right) {
            int mid = left + (right - left) / 2;
            vector<double> simulation = simulate(probability, mid);
            if (!simulation.empty() && simulation.back() >= targetTotal) {
                result = mid;
                right = mid - 1;
            } else {
                left = mid + 1;
            }
        }
        return result;
    }
};

class BonusOptimizer {
public:
    static int minBonusForTarget(int days, int targetHires,
                                 function<double(int)> adoptionProb,
                                 double eps = 1e-3) {
        int left = 0, right = 10000, result = -1;
        while (left <= right) {
            int midBonus = left + (right - left) / 2;
            double probability = adoptionProb(midBonus);
            vector<double> simulation = NetworkGrowthSimulator::simulate(probability, days);
            bool canAchieve = (!simulation.empty() && simulation.back() >= targetHires - eps);
            if (canAchieve) {
                result = midBonus;
                right = midBonus - 10;
            } else {
                left = midBonus + 10;
            }
        }
        if (result >= 0) return ((result + 9) / 10) * 10;
        return -1;
    }
};

int main() {
    ReferralNetwork network;
    network.addReferral(1, 2);
    network.addReferral(1, 3);
    network.addReferral(2, 4);
    network.addReferral(3, 5);
    network.addReferral(4, 6);

    cout << "Referral Network Analysis\n";
    cout << "Direct referrals for user 1: ";
    auto directRefs = network.getDirectReferrals(1);
    for (int ref : directRefs) cout << ref << " ";
    cout << "\nTotal reach for user 1: " << network.getTotalReferralCount(1) << "\n";

    cout << "\nTop 3 referrers by reach:\n";
    for (const auto& p : network.getTopReferrersByReach(3))
        cout << "User " << p.first << ": " << p.second << " total referrals\n";

    cout << "\nTop 3 by unique reach expansion:\n";
    for (const auto& p : network.getTopByUniqueReach(3))
        cout << "User " << p.first << ": " << p.second << " unique new reach\n";

    cout << "\nTop 3 by flow centrality:\n";
    for (const auto& p : network.getTopByFlowCentrality(3))
        cout << "User " << p.first << ": " << p.second << " centrality score\n";

    cout << "\n Growth Simulation\n";
    auto simulation = NetworkGrowthSimulator::simulate(0.1, 10);
    for (int i = 0; i < simulation.size(); i++)
        cout << "Day " << (i + 1) << ": " << simulation[i] << "\n";
    cout << "Days to reach 500 referrals: " << NetworkGrowthSimulator::daysToTarget(0.1, 500) << "\n";

    cout << "\nBonus Optimization\n";
    auto adoptionFunction = [](int bonus) -> double {
        return min(0.5, 0.01 + (bonus / 1000.0) * 0.3);
    };
    cout << "Minimum bonus to achieve 1000 hires in 30 days: $"
         << BonusOptimizer::minBonusForTarget(30, 1000, adoptionFunction) << "\n";

    return 0;
}
