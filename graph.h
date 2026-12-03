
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
public:
	Graph(int v)
	{
		vertices = v;
		adjList = new Node * [v];
		for (int i = 0; i < v; i++)
		{
			adjList[i] = NULL;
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

	void BFS(int start)
	{
		bool* visited = new bool[vertices];

		for (int i = 0; i < vertices; i++)
		{
			visited[i] = false;
		}

		int* queue = new int[vertices];

		int front = 0;
		int rear = 0;

		queue[rear] = start;
		rear++;

		visited[start] = true;
		while (front < rear)
		{
			int current = queue[front];
			front++;

			cout << current << " ";

			Node* temp = adjList[current];

			while (temp != NULL)
			{
				int neighbor = temp->vertex;

				if (visited[neighbor] == false)
				{
					visited[neighbor] = true;

					queue[rear] = neighbor;
					rear++;
				}

				temp = temp->next;
			}
		}

		cout << endl;

		delete[] visited;
		delete[] queue;
	}

	void DFS(int current, bool visited[])
	{
		visited[current] = true;

		cout << current << " ";

		Node* temp = adjList[current];

		while (temp != NULL)
		{
			int neighbor = temp->vertex;

			if (visited[neighbor] == false)
			{
				DFS(neighbor, visited);
			}

			temp = temp->next;
		}
	}

	void startDFS(int start)
	{
		bool* visited = new bool[vertices];

		for (int i = 0; i < vertices; i++)
		{
			visited[i] = false;
		}

		cout << "DFS Traversal: ";

		DFS(start, visited);

		cout << endl;

		delete[] visited;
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

