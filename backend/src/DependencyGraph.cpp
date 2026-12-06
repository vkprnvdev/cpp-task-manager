#include "DependencyGraph.h"
#include <queue>
#include <unordered_set>
#include <algorithm>

bool DependencyGraph::addDependency(int taskId, int dependsOnId)
{
    if (taskId == dependsOnId)
        return false;

    auto &vec = adjList[dependsOnId];
    for (int existing : vec)
    {
        if (existing == taskId)
            return false;
    }
    vec.push_back(taskId);

    if (hasCycleDFS())
    {
        vec.pop_back();
        if (vec.empty())
            adjList.erase(dependsOnId);
        return false;
    }
    return true;
}

bool DependencyGraph::removeDependency(int taskId, int dependsOnId)
{
    auto it = adjList.find(dependsOnId);
    if (it == adjList.end())
        return false;

    auto &vec = it->second;
    for (auto vit = vec.begin(); vit != vec.end(); ++vit)
    {
        if (*vit == taskId)
        {
            vec.erase(vit);
            if (vec.empty())
                adjList.erase(it);
            return true;
        }
    }
    return false;
}

void DependencyGraph::removeTask(int taskId)
{
    adjList.erase(taskId);

    for (auto &[from, vec] : adjList)
    {
        vec.erase(std::remove(vec.begin(), vec.end(), taskId), vec.end());
    }
    for (auto it = adjList.begin(); it != adjList.end();)
    {
        if (it->second.empty())
            it = adjList.erase(it);
        else
            ++it;
    }
}

void DependencyGraph::clear()
{
    adjList.clear();
}

const std::unordered_map<int, std::vector<int>> &DependencyGraph::getAdjacencyList() const
{
    return adjList;
}

bool DependencyGraph::hasCycleDFS() const
{
    std::unordered_map<int, int> color;
    std::unordered_set<int> allNodes;
    for (const auto &[from, vec] : adjList)
    {
        allNodes.insert(from);
        for (int to : vec)
            allNodes.insert(to);
    }

    std::function<bool(int)> dfs = [&](int u) -> bool {
        color[u] = 1;
        auto it = adjList.find(u);
        if (it != adjList.end())
        {
            for (int v : it->second)
            {
                int cv = color.count(v) ? color[v] : 0;
                if (cv == 1)
                    return true;
                if (cv == 0 && dfs(v))
                    return true;
            }
        }
        color[u] = 2;
        return false;
    };

    for (int node : allNodes)
    {
        if (!color.count(node))
        {
            if (dfs(node))
                return true;
        }
    }
    return false;
}

std::vector<Task> DependencyGraph::buildRecommendationOrder(const std::vector<Task> &tasks) const
{
    std::unordered_map<int, std::vector<int>> localAdj = adjList;
    std::unordered_map<int, int> indegree;
    std::unordered_set<int> allNodes;

    for (const auto &[from, vec] : localAdj)
    {
        allNodes.insert(from);
        for (int to : vec)
            allNodes.insert(to);
    }
    for (const Task &t : tasks)
        allNodes.insert(t.id);

    for (int node : allNodes)
        indegree[node] = 0;
    for (const auto &[from, vec] : localAdj)
    {
        for (int to : vec)
            indegree[to]++;
    }

    auto findTask = [&](int id) -> const Task* {
        for (const Task &t : tasks)
            if (t.id == id)
                return &t;
        return nullptr;
    };

    auto cmp = [&](int a, int b) {
        const Task *ta = findTask(a);
        const Task *tb = findTask(b);
        int pa = ta ? ta->priority : 0;
        int pb = tb ? tb->priority : 0;
        if (pa != pb)
            return pa < pb;
        std::string da = ta ? ta->deadline : "9999-99-99";
        std::string db = tb ? tb->deadline : "9999-99-99";
        if (da != db)
            return da > db;
        return a > b;
    };
    std::priority_queue<int, std::vector<int>, decltype(cmp)> pq(cmp);

    for (const auto &[node, deg] : indegree)
    {
        if (deg == 0)
            pq.push(node);
    }

    std::vector<Task> result;
    result.reserve(tasks.size());

    while (!pq.empty())
    {
        int u = pq.top();
        pq.pop();

        for (const Task &t : tasks)
        {
            if (t.id == u)
            {
                result.push_back(t);
                break;
            }
        }

        auto it = localAdj.find(u);
        if (it != localAdj.end())
        {
            for (int v : it->second)
            {
                indegree[v]--;
                if (indegree[v] == 0)
                    pq.push(v);
            }
        }
    }

    std::unordered_set<int> inResult;
    for (const Task &t : result)
        inResult.insert(t.id);
    for (const Task &t : tasks)
    {
        if (!inResult.count(t.id))
            result.push_back(t);
    }

    return result;
}