#include <bits/stdc++.h>
using namespace std;

class LRUCache {
public:
    class Node {
    public:
        int key;
        int value;
        Node* prev;
        Node* next;
        chrono::steady_clock::time_point expiry;

        Node(int key, int value, int ttlSeconds) {
            this->key = key;
            this->value = value;
            prev = next = nullptr;
            expiry = chrono::steady_clock::now() + chrono::seconds(ttlSeconds);
        }
    };

private:
    int cap;
    int ttl;  // TTL in seconds

    unordered_map<int, Node*> mp;

    Node* head;
    Node* tail;

    mutex mtx;

    // Add node right after head (MRU)
    void addNode(Node* node) {
        Node* temp = head->next;
        node->next = temp;
        node->prev = head;
        head->next = node;
        temp->prev = node;
    }

    // Remove node from list
    void deleteNode(Node* node) {
        Node* p = node->prev;
        Node* n = node->next;
        p->next = n;
        n->prev = p;
    }

    bool isExpired(Node* node) const {
        return chrono::steady_clock::now() > node->expiry;
    }

public:
    LRUCache(int capacity, int ttlSeconds)
        : cap(capacity), ttl(ttlSeconds) {
        head = new Node(-1, -1, ttl);
        tail = new Node(-1, -1, ttl);
        head->next = tail;
        tail->prev = head;
    }

    int get(int key) {
        lock_guard<mutex> lock(mtx);

        if (mp.find(key) == mp.end())
            return -1;

        Node* node = mp[key];

        // TTL check
        if (isExpired(node)) {
            mp.erase(key);
            deleteNode(node);
            delete node;
            return -1;
        }

        // Move to MRU
        deleteNode(node);
        addNode(node);
        mp[key] = node;

        return node->value;
    }

    void put(int key, int value) {
        lock_guard<mutex> lock(mtx);

        // If key exists, remove old node
        if (mp.find(key) != mp.end()) {
            Node* node = mp[key];
            mp.erase(key);
            deleteNode(node);
            delete node;
        }

        // Remove expired nodes from LRU side
        while (tail->prev != head && isExpired(tail->prev)) {
            Node* expired = tail->prev;
            mp.erase(expired->key);
            deleteNode(expired);
            delete expired;
        }

        // Evict LRU if still full
        if (mp.size() >= cap) {
            Node* lru = tail->prev;
            mp.erase(lru->key);
            deleteNode(lru);
            delete lru;
        }

        Node* newNode = new Node(key, value, ttl);
        addNode(newNode);
        mp[key] = newNode;
    }

    ~LRUCache() {
        // Clean up all nodes
        Node* curr = head;
        while (curr) {
            Node* next = curr->next;
            delete curr;
            curr = next;
        }
    }
};
