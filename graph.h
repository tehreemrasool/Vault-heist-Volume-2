
#pragma once
#include <iostream>
using namespace std;
struct Node
{
	int vertex;
	Node* next;

	Node(int v)
	{
		vertex = v;
		next = NULL;

	}
};

class Graph
{
	int vertices;
	Node** adjList;
	bool *visitedNodes;
	bool* visitedNodesDFS;
	int* stack;
	int* discovered;
	int *queue;
	int top;
	int front;
	int rear;
public:
	Graph(int v)
	{
		front = 0;
		rear = 0;
		top = -1;
		vertices = v;
		discovered = new int[v];
		stack = new int[v];
		adjList = new Node * [v];
		visitedNodes = new bool[v];
		visitedNodesDFS = new bool[v];
		queue = new int[v];
		for (int i = 0; i < v; i++)
		{
			discovered[i] = 0;
			adjList[i] = NULL;
			visitedNodes[i] = false;
			visitedNodesDFS[i] = false;
		}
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
		}
		delete[] visitedNodes; delete[] visitedNodesDFS;
		delete[] stack; delete[] discovered; delete[] queue;
		delete[] adjList;
	}

	void addOneDirection(int src, int dest)
	{
		Node* newNode = new Node(dest);
		newNode->next = adjList[src];
		adjList[src] = newNode;
	}
	void addTwoDirection(int src, int dest)
	{
		Node* newNode = new Node(dest);
		newNode->next = adjList[src];
		adjList[src] = newNode;

		newNode = new Node(src);
		newNode->next = adjList[dest];
		adjList[dest] = newNode;
	}
	int getVertices() const { return vertices; }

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
		if (front > rear || queue[front] != next) return false;   // must be front of queue
		front++;
		visitedNodes[next] = true;
		for (int i = 0; i < vertices; i++)                      // ascending order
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
		while (t >= 0 && !hasUnvisitedNeighbor(stack[t])) t--;     // find where we must be
		if (t < 0 || !hasEdge(stack[t], next)) return false;       // no changes made on failure
		top = t;                                                   // backtrack only now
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


//---------------Edge List


struct Edge
{
	int u, v;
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

	int degree(int v) const
	{
		int d = 0;
		for (int i = 0; i < count; i++)
			if (edges[i].u == v || edges[i].v == v) d++;
		return d;
	}
};

