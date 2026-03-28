#include <iostream>
#include <vector>
#include <queue>
#include <algorithm>
#include <string>
#include <fstream>
#include <random>
#include <chrono>
#include <map>
#include <memory>

using namespace std;

struct Process
{
    string id;
    int arrival_time;
    int burst_time;
    int priority;
    int remaining_time;
    int waiting_time = 0;
    int turnaround_time = 0;
    int deadline = 0;
};

void calculateMetrics(const vector<Process>& processes, int total_time,
                      double& avg_wait, double& avg_turn,
                      double& cpu_util, double& throughput)
{
    avg_wait = 0;
    avg_turn = 0;

    for (auto& p : processes)
    {
        avg_wait += p.waiting_time;
        avg_turn += p.turnaround_time;
    }

    int n = processes.size();
    avg_wait /= n;
    avg_turn /= n;

    int total_burst = 0;
    for (auto& p : processes) total_burst += p.burst_time;

    cpu_util = (double) total_burst / total_time * 100;
    throughput = (double) n / total_time;
}

void printGantt(const vector<pair<string,int>>& gantt)
{
    cout << "Gantt Chart:\n";
    for (auto& g : gantt)
        cout << g.first << "(" << g.second << ") ";
    cout << "\n";
}

void printResults(const vector<Process>& processes, int total_time,
                  const vector<pair<string,int>>& gantt)
{
    double avg_wait, avg_turn, cpu_util, throughput;

    calculateMetrics(processes, total_time, avg_wait, avg_turn, cpu_util, throughput);

    cout << "Average Waiting Time: " << avg_wait << "\n";
    cout << "Average Turnaround Time: " << avg_turn << "\n";
    cout << "CPU Utilization: " << cpu_util << "%\n";
    cout << "Throughput: " << throughput << "\n";

    printGantt(gantt);
}

class Scheduler
{
public:
    virtual void schedule(vector<Process>& processes,
                          vector<pair<string,int>>& gantt,
                          int& total_time) = 0;
};

class RoundRobinScheduler : public Scheduler
{
    int quantum;

public:
    RoundRobinScheduler(int q) : quantum(q) {}

    void schedule(vector<Process>& processes,
                  vector<pair<string,int>>& gantt,
                  int& total_time) override
    {
        for (auto& p : processes)
            p.remaining_time = p.burst_time;

        queue<Process*> q;
        int time = 0, idx = 0;

        while (!q.empty() || idx < processes.size())
        {
            while (idx < processes.size() && processes[idx].arrival_time <= time)
                q.push(&processes[idx++]);

            if (q.empty())
            {
                time++;
                continue;
            }

            Process* cur = q.front();
            q.pop();

            int run = min(quantum, cur->remaining_time);
            gantt.push_back({cur->id, run});

            cur->remaining_time -= run;
            time += run;

            while (idx < processes.size() && processes[idx].arrival_time <= time)
                q.push(&processes[idx++]);

            if (cur->remaining_time > 0)
                q.push(cur);
            else
            {
                cur->turnaround_time = time - cur->arrival_time;
                cur->waiting_time = cur->turnaround_time - cur->burst_time;
            }
        }

        total_time = time;
    }
};

int main(int argc, char* argv[])
{
    vector<Process> processes =
    {
        {"P1",0,8,2},
        {"P2",1,4,1},
        {"P3",2,9,3},
        {"P4",3,5,4}
    };

    int quantum = 4;

    unique_ptr<Scheduler> scheduler;
    scheduler = make_unique<RoundRobinScheduler>(quantum);

    vector<pair<string,int>> gantt;
    int total_time = 0;

    scheduler->schedule(processes, gantt, total_time);

    printResults(processes, total_time, gantt);

    return 0;
}