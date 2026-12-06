
#pragma once
#include <iostream>
using namespace std;
#include <climits>
//---------------Edge List


struct Edge
{
	int u, v;
	int cost;

};
class EdgeList
{
	Edge* edges;
	int count;
	int capacity;
public:
	EdgeList(int maxEdges) : count(0), capacity(maxEdges) { edges = new Edge[maxEdges]; }
	~EdgeList() { delete[] edges; }

	EdgeList(const EdgeList&) = delete;
	EdgeList& operator=(const EdgeList&) = delete;

	void addEdge(int u, int v)
	{
		if (count < capacity)
		{
			edges[count].u = u;
			edges[count].v = v;
			count++;
		}
	}

	int size() const { return count; }
	Edge get(int i) const { return edges[i]; }
	Edge getEdge(int u, int v)
	{
		for (int i = 0; i < count; i++)
		{
			if ((edges[i].u == u && edges[i].v == v) ||
				(edges[i].u == v && edges[i].v == u)) return edges[i];
		}
		Edge none = { -1, -1 };
		return none;
	}
	void addCost(int u, int v, int c)
	{
		for (int i = 0; i < count; i++)
		{
			if((edges[i].u == u && edges[i].v == v) ||(edges[i].u == v && edges[i].v == u)) edges[i].cost = c;
		}

	}
	int costOf(int u, int v)
	{
		for (int i = 0; i < count; i++)
		{
			if ((edges[i].u == u && edges[i].v == v) ||
				(edges[i].u == v && edges[i].v == u)) return edges[i].cost;
		}
		return -1;

	}
	int degree(int v) const
	{
		int d = 0;
		for (int i = 0; i < count; i++)
			if (edges[i].u == v || edges[i].v == v) d++;
		return d;
	}
};

//adj list
struct Node
{
	int vertex;
	Node* next;
	int distance;

	Node(int v)
	{
		vertex = v;
		next = NULL;
		distance = INT_MAX;
	}

	
};

class Graph
{
	int vertices;
	Node** adjList;
	Node** vertexNodes;
	bool *visitedNodes;
	bool* visitedNodesDFS;
	int* stack;
	int* discovered;
	int *queue;
	int top;
	int front;
	int rear;



	// bridge
	EdgeList edges;
	int time;
	int* dt;
	int* low;
public:
	Graph(int v) : edges(v* (v - 1) / 2 + 1) 
	{
		front = 0;
		rear = 0;
		top = -1;
		vertices = v;
		discovered = new int[v];
		stack = new int[v];
		adjList = new Node * [v];
		visitedNodes = new bool[v];
		vertexNodes = new Node * [v];
		visitedNodesDFS = new bool[v];
		queue = new int[v];
		for (int i = 0; i < v; i++)
		{
			discovered[i] = 0;
			adjList[i] = NULL;
			vertexNodes[i] = new Node(i);
			visitedNodes[i] = false;
			visitedNodesDFS[i] = false;
		}
		dt = new int[vertices];
		low = new int[vertices];
	}
	~Graph()
	{
		for (int i = 0; i < vertices; i++)
		{
			while (adjList[i] != NULL)
			{
				Node* old = adjList[i];
				adjList[i] = old->next;
				delete old;
			}
			delete vertexNodes[i];


		}
		delete[] dt;
		delete[] low;
		delete[] visitedNodes; delete[] visitedNodesDFS;
		delete[] stack; delete[] discovered; delete[] queue;
		delete[] adjList;
		delete[]vertexNodes;
	}
	
	void addOneDirection(int src, int dest)
	{
		Node* newNode = new Node(dest);
		newNode->next = adjList[src];
		adjList[src] = newNode;

		edges.addEdge(src, dest);
	}
	void addTwoDirection(int src, int dest)
	{
		Node* newNode = new Node(dest);
		newNode->next = adjList[src];
		adjList[src] = newNode;

		newNode = new Node(src);
		newNode->next = adjList[dest];
		adjList[dest] = newNode;


		edges.addEdge(src, dest);
	}
	int getVertices() const { return vertices; }
	void setCost(int u, int v, int c) { edges.addCost(u, v, c); }
	int getCost(int u, int v) { return edges.costOf(u, v); }
	int getDistance(int v) const { return vertexNodes[v]->distance; }
	int getDegree(int src) const
	{
		Node* n = adjList[src];
		int c=0;
		while (n != NULL)
		{
			n = n->next;
			c++;
		}
		return c;
	}
	bool hasEdge(int u, int v) const
	{
		for (Node* n = adjList[u]; n != NULL; n = n->next)
			if (n->vertex == v) return true;
		return false;
	}
	void getNeighbors(int v, int neighbors[],int &c)
	{
		c = 0;
		for (Node* n = adjList[v]; n != NULL; n = n->next)
		{
			neighbors[c++] = n->vertex;
		}
	}

	void startBFS(int start)
	{
		for (int i = 0; i < vertices; i++) { visitedNodes[i] = false; discovered[i] = 0; }
		front = 0; rear = 0;
		queue[0] = start;
		discovered[start] = 1;
	}
	void startDFS(int start)
	{
		for (int i = 0; i < vertices; i++) visitedNodesDFS[i] = false;
		top = 0;
		stack[0] = start;
		visitedNodesDFS[start] = true;
	}

	bool checkBFS(int next)
	{
		if (front > rear || queue[front] != next) return false;   
		front++;
		visitedNodes[next] = true;
		for (int i = 0; i < vertices; i++)                      
			if (hasEdge(next, i) && !discovered[i])
			{
				queue[++rear] = i;
				discovered[i] = 1;
			}
		return true;
	}
	bool bfsDone() const { return front > rear; }


	bool hasUnvisitedNeighbor(int v) const
	{
		for (Node* n = adjList[v]; n; n = n->next)
			if (!visitedNodesDFS[n->vertex]) return true;
		return false;
	}

	bool checkDFS(int next)
	{
		if (visitedNodesDFS[next]) return false;
		int t = top;
		while (t >= 0 && !hasUnvisitedNeighbor(stack[t])) t--;     
		if (t < 0 || !hasEdge(stack[t], next)) return false;       
		top = t;                                                   
		stack[++top] = next;
		visitedNodesDFS[next] = true;
		return true;
	}
	bool dfsDone() const
	{
		for (int i = 0; i <= top; i++) if (hasUnvisitedNeighbor(stack[i])) return false;
		return true;
	}


	bool DFSCycle(int current, int parent, bool visited[])
	{
		visited[current] = true;

		Node* temp = adjList[current];

		while (temp != NULL)
		{
			int neighbor = temp->vertex;

			if (visited[neighbor] == false)
			{
				if (DFSCycle(neighbor, current, visited))
				{
					return true;
				}
			}
			else if (neighbor != parent)
			{
				return true;
			}

			temp = temp->next;
		}

		return false;
	}

	bool detectCycle()
	{
		bool* visited = new bool[vertices];

		for (int i = 0; i < vertices; i++)
		{
			visited[i] = false;
		}

		for (int i = 0; i < vertices; i++)
		{
			if (visited[i] == false)
			{
				if (DFSCycle(i, -1, visited))
				{
					delete[] visited;
					return true;
				}
			}
		}

		delete[] visited;
		return false;
	}

	int getQueueFront() const { return front; }
	int getQueueRear()  const { return rear; }
	int getQueueAt(int i) const { return queue[i]; }
	int getStackAt(int i) const { return stack[i]; }
	int dfsActiveTop() const
	{
		int t = top;
		while (t >= 0 && !hasUnvisitedNeighbor(stack[t])) t--;
		return t;
	}

	int labelComponents(int comp[])
	{
		for (int i = 0; i < vertices; i++) comp[i] = -1;
		int count = 0;
		int* q = new int[vertices];
		for (int s = 0; s < vertices; s++)
		{
			if (comp[s] != -1) continue;
			int f = 0, r = 0;
			q[r++] = s;
			comp[s] = count;
			while (f < r)
			{
				int cur = q[f++];
				for (Node* n = adjList[cur]; n; n = n->next)
					if (comp[n->vertex] == -1)
					{
						comp[n->vertex] = count;
						q[r++] = n->vertex;
					}
			}
			count++;
		}
		delete[] q;
		return count;
	}

	
	// connected component

	void connectedComponents()
	{
		bool* visited = new bool[vertices];

		for (int i = 0; i < vertices; i++)
		{
			visited[i] = false;
		}
		int count = 0;
		for (int i = 0; i < vertices; i++)
		{
			if (!visited[i])
			{
				count++;
			}
		}
	}

	//-----------------DIJKSTRA ALGO


	void startDijkstra(Node* curr, bool visited[], int n)
	{
		if (n >= vertices || curr == NULL)
			return;

		int u = curr->vertex;

		Node* temp = adjList[u];

		while (temp != NULL)
		{
			int v = temp->vertex;

			if (!visited[v])
			{
				int cost = edges.costOf(u, v);

				int du = curr->distance;
				int dv = vertexNodes[v]->distance;

				int d = du + cost;

				if (d < dv)
				{
					vertexNodes[v]->distance = d;
				}
			}

			temp = temp->next;
		}
		visited[u] = true;
		Node* shortest = NULL;

		for (int i = 0; i < vertices; i++)
		{
			if (!visited[i])
			{
				if (shortest == NULL ||
					vertexNodes[i]->distance < shortest->distance)
				{
					shortest = vertexNodes[i];
				}
			}
		}

		if (shortest == NULL || shortest->distance == INT_MAX)
			return;
		startDijkstra(shortest, visited, n + 1);
	}

	void dijkstra(int source)
	{
		bool* visited = new bool[vertices];
		for (int i = 0; i < vertices; i++)
		{
			visited[i] = false;
			vertexNodes[i]->distance = INT_MAX;
		}

		vertexNodes[source]->distance = 0;
		startDijkstra(vertexNodes[source], visited, 0);
		

		delete[] visited;
	}


	//-----------------bellman ford algo

	void bellmanFord(int source)
	{
		for (int i = 0; i < vertices; i++)
		{
			vertexNodes[i]->distance = INT_MAX;
		}

		vertexNodes[source]->distance = 0;
		for (int i = 0; i < vertices - 1; i++)
		{
			for (int u = 0; u < vertices; u++)
			{
				Node* temp = adjList[u];

				while (temp != NULL)
				{
					int v = temp->vertex;
					int cost = edges.costOf(u, v);

					if (vertexNodes[u]->distance != INT_MAX)
					{
						int d = vertexNodes[u]->distance + cost;

						if (d < vertexNodes[v]->distance)
						{
							vertexNodes[v]->distance = d;
						}
					}

					temp = temp->next;
				}
			}
		}
	}
	//---------------BRIDGE
	Edge DFSbridge(int u, bool visited[], int parent)
	{
		visited[u] = true;
		dt[u] = low[u] = ++time;

		Node* temp = adjList[u];

		while (temp != NULL)
		{
			int v = temp->vertex;

			if (!visited[v])
			{
				Edge result = DFSbridge(v, visited, u);
				if (result.u != -1)
					return result;

				low[u] = min(low[u], low[v]);
				if (low[v] > dt[u])
				{
					return edges.getEdge(u, v);
				}
			}
			else if (v != parent)
			{
				low[u] = min(low[u], dt[v]);
			}

			temp = temp->next;
		}

		return { -1, -1 };
	}

	Edge findBridge()
	{
		time = 0;
		bool* visited = new bool[vertices];

		for (int i = 0; i < vertices; i++)
		{
			dt[i] = 0;
			low[i] = 0;
			visited[i] = false;
		}

		Edge result = { -1, -1 };

		for (int i = 0; i < vertices; i++)
		{
			if (!visited[i])
			{
				result = DFSbridge(i, visited, -1);

				if (result.u != -1)
					break;
			}
		}

		delete[] visited;
		return result;
	}

	// ----articulation point

	int DFSarticulation(int u, bool visited[], int parent)
	{
		visited[u] = true;
		dt[u] = low[u] = ++time;

		int children = 0;

		Node* temp = adjList[u];

		while (temp != NULL)
		{
			int v = temp->vertex;

			if (!visited[v])
			{
				children++;

				int result = DFSarticulation(v, visited, u);

				if (result != -1)
					return result;

				low[u] = min(low[u], low[v]);
				if (parent != -1 && low[v] >= dt[u])
					return u;
			}
			else if (v != parent)
			{
				low[u] = min(low[u], dt[v]);
			}

			temp = temp->next;
		}
		if (parent == -1 && children > 1)
			return u;

		return -1;
	}

	int findArticulationPoint()
	{
		time = 0;
		bool* visited = new bool[vertices];

		for (int i = 0; i < vertices; i++)
		{
			dt[i] = 0;
			low[i] = 0;
			visited[i] = false;
		}

		int result = -1;

		for (int i = 0; i < vertices; i++)
		{
			if (!visited[i])
			{
				result = DFSarticulation(i, visited, -1);

				if (result != -1)
					break;
			}
		}

		delete[] visited;
		return result;
	}
};

inline bool checkDegree(const Graph &g, int src, int deg)
{
	int d = g.getDegree(src);
	return d == deg;
}

//---------------------adj matrix
class GraphMatrix
{
	int vertices;
	int** arr;

public:
	GraphMatrix(int v)
	{
		vertices = v;
		arr = new int*[v];

		for (int i = 0; i < v; i++)
		{
			arr[i] = new int[v];
			for (int j = 0; j < v; j++)
			{
				arr[i][j] = 0;
			}
		}
	}
	~GraphMatrix()
	{
		for (int i = 0; i < vertices; i++) delete[] arr[i];
		delete[] arr;
	}

	void addEdgeBI(int src, int dest)
	{
		arr[src][dest] = 1;
		arr[dest][src] = 1;
	}

	void addEdgeUni(int src, int dest)
	{
		arr[src][dest] = 1;

	}

	int degree(int v)
	{
		int count = 0;
		for (int i = 0; i < vertices; i++)
		{
			if (arr[v][i] == 1) count++;

		}
		return count;

	}

	void getNeigbours(int v, int neigbours[], int& c)
	{
		c = 0;
		for (int i = 0; i < vertices; i++)

		{
			if (arr[v][i] == 1)
			{
				neigbours[c++] = i;
			}
		}
	}

	bool hasEdge(int u, int v) const { return arr[u][v] != 0; }
};


//------------------

class FlowNetwork
{
	int V;
	int** capacity;   
	int** residual;   

	int* parent;      
	int* queue;       
	bool* visited;    

public:
	FlowNetwork(int v) : V(v)
	{
		capacity = new int* [V];
		residual = new int* [V];
		for (int i = 0; i < V; i++)
		{
			capacity[i] = new int[V];
			residual[i] = new int[V];
			for (int j = 0; j < V; j++) capacity[i][j] = residual[i][j] = 0;
		}
		parent = new int[V];
		queue = new int[V];
		visited = new bool[V];
		for (int i = 0; i < V; i++) { parent[i] = -1; queue[i] = 0; visited[i] = false; }
	}

	~FlowNetwork()
	{
		for (int i = 0; i < V; i++) { delete[] capacity[i]; delete[] residual[i]; }
		delete[] capacity;
		delete[] residual;
		delete[] parent;
		delete[] queue;
		delete[] visited;
	}

	FlowNetwork(const FlowNetwork&) = delete;
	FlowNetwork& operator=(const FlowNetwork&) = delete;

	bool addRoad(int u, int v, int cap)
	{
		if (u < 0 || u >= V || v < 0 || v >= V || u == v || cap <= 0) return false;
		if (capacity[v][u] > 0) return false;
		capacity[u][v] = cap;
		residual[u][v] = cap;
		return true;
	}
	void reset()
	{
		for (int i = 0; i < V; i++)
			for (int j = 0; j < V; j++) residual[i][j] = capacity[i][j];
	}
	int getVertices() const { return V; }
	int getCapacity(int u, int v) const { return capacity[u][v]; }
	int getResidual(int u, int v) const { return residual[u][v]; }
	bool hasRoad(int u, int v) const { return capacity[u][v] > 0; }
	int flowOn(int u, int v) const
	{
		if (capacity[u][v] <= 0) return 0;
		return capacity[u][v] - residual[u][v];
	}

	bool findPath(int source, int sink, int path[], int& len)
	{
		for (int i = 0; i < V; i++) { visited[i] = false; parent[i] = -1; }
		int front = 0, rear = 0;
		queue[rear++] = source;
		visited[source] = true;

		while (front < rear && !visited[sink])
		{
			int u = queue[front++];
			for (int v = 0; v < V; v++)
			{
				if (!visited[v] && residual[u][v] > 0)
				{
					visited[v] = true;
					parent[v] = u;
					queue[rear++] = v;
				}
			}
		}

		len = 0;
		if (!visited[sink]) return false;

		int tmp[64];
		int n = 0;
		for (int v = sink; v != -1 && n < 64; v = parent[v]) tmp[n++] = v;
		for (int i = 0; i < n; i++) path[i] = tmp[n - 1 - i];
		len = n;
		return true;
	}
	int bottleneck(const int path[], int len) const
	{
		int best = INT_MAX;
		for (int i = 0; i + 1 < len; i++)
			if (residual[path[i]][path[i + 1]] < best) best = residual[path[i]][path[i + 1]];
		return best;
	}
	bool isValidPath(const int path[], int len) const
	{
		if (len < 2) return false;
		for (int i = 0; i + 1 < len; i++)
			if (residual[path[i]][path[i + 1]] <= 0) return false;
		return true;
	}

	bool push(const int path[], int len, int amount)
	{
		if (amount <= 0 || !isValidPath(path, len) || amount > bottleneck(path, len)) return false;
		for (int i = 0; i + 1 < len; i++)
		{
			residual[path[i]][path[i + 1]] -= amount;
			residual[path[i + 1]][path[i]] += amount;
		}
		return true;
	}

	int edmondsKarp(int source, int sink)
	{
		int path[64], len = 0, total = 0;
		while (findPath(source, sink, path, len))
		{
			int f = bottleneck(path, len);
			push(path, len, f);
			total += f;
		}
		return total;
	}
	int referenceMaxFlow(int source, int sink) const
	{
		FlowNetwork copy(V);
		for (int i = 0; i < V; i++)
			for (int j = 0; j < V; j++)
				if (capacity[i][j] > 0) copy.addRoad(i, j, capacity[i][j]);
		return copy.edmondsKarp(source, sink);
	}
	int totalFlow(int source) const
	{
		int total = 0;
		for (int v = 0; v < V; v++) total += flowOn(source, v) - flowOn(v, source);
		return total;
	}
	bool respectsCapacity() const
	{
		for (int u = 0; u < V; u++)
			for (int v = 0; v < V; v++)
			{
				if (capacity[u][v] <= 0) continue;
				int f = capacity[u][v] - residual[u][v];
				if (f < 0 || f > capacity[u][v]) return false;
			}
		return true;
	}
	bool conservesFlow(int source, int sink) const
	{
		for (int v = 0; v < V; v++)
		{
			if (v == source || v == sink) continue;
			int in = 0, out = 0;
			for (int u = 0; u < V; u++) { in += flowOn(u, v); out += flowOn(v, u); }
			if (in != out) return false;
		}
		return true;
	}
	bool isMaximum(int source, int sink)
	{
		int path[64], len = 0;
		return !findPath(source, sink, path, len);
	}

	void minCutSide(int source, bool side[])
	{
		for (int i = 0; i < V; i++) side[i] = false;
		int front = 0, rear = 0;
		queue[rear++] = source;
		side[source] = true;
		while (front < rear)
		{
			int u = queue[front++];
			for (int v = 0; v < V; v++)
				if (!side[v] && residual[u][v] > 0) { side[v] = true; queue[rear++] = v; }
		}
	}

	int cutCapacity(const bool side[]) const
	{
		int total = 0;
		for (int u = 0; u < V; u++)
			for (int v = 0; v < V; v++)
				if (side[u] && !side[v]) total += capacity[u][v];
		return total;
	}
};