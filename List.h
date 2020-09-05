/*
Unordered singly linked list template. Adds all new items to the head. Can retrive items based on name, position in list, or value. Stores dynamic size of list. 
*/

#ifndef LIST_H
#define LIST_H

#include <iostream>
using namespace std;

template <class T>
class List {
  class Node {
  public:
    T *data;
    Node *next;
  };

public:
  List();
  ~List();
  void add(T *t);
  void remove(T *t);
  T* get(string n);
  T* get(int n);
  T* get(int x, int y);
  int getSize();

private:
  Node *head;
  int size;
};


template <class T>
List<T>::List() : head(NULL), size(0) {}

template <class T>
List<T>::~List() {
  Node *currNode = head;
  Node *nextNode;

  while (currNode != NULL) {
    nextNode = currNode->next;
    delete currNode->data;
    delete currNode;
    currNode = nextNode;
  }
}

template <class T>
void List<T>::add(T *t) {
  Node *tmpNode = new Node;
  tmpNode->data = t;
  tmpNode->next = head;

  head = tmpNode;
  ++size;
}

template <class T>
void List<T>::remove(T *t) {
  Node *currNode;
  Node *prevNode;

  currNode = head;
  prevNode = NULL;

  while (currNode != NULL)
  {
    if (currNode->data == t)
      break;

    prevNode = currNode;
    currNode = currNode->next;
  }

  if (currNode == NULL)
  { return; }

  if (prevNode == NULL)
    head = currNode->next;
  else
    prevNode->next = currNode->next;

  delete currNode;
}

//get by temp
template <class T>
T* List<T>::get(string n) {
  Node *currNode;
  Node *prevNode;

  currNode = head;
  prevNode = NULL;

  while (currNode != NULL)
  {
    if (currNode->data->getName() == n)
      return currNode->data;

    prevNode = currNode;
    currNode = currNode->next;
  }
  return NULL;
}

//get by list position
template <class T>
T* List<T>::get(int n) {
  Node *currNode = head;
  int i = 0;

  while (currNode != NULL)
  {
    if (i == n)
      return currNode->data;

    currNode = currNode->next;
    ++i;
  }
  return NULL;
}

template <class T>
int List<T>::getSize() { return size; }

#endif
