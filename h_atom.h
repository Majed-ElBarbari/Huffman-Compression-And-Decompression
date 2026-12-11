#ifndef H_ATOM_H
#define H_ATOM_H
#include <cstdio>
#include <cstdlib>
#include <ratio>
#include "h_const.h"
// #include "h_tree.h"
using namespace std;

struct code
{
	char original;
	char* translated;
	char translated_length;
	char bits;
	code()
	{
		translated_length = 0;
	}
	void find_bits()
	{
		if (translated_length)
		{
			bits = 0;
			for (int i = 0; i < translated_length; i++)
			{
				bits |= ((translated[i]-'0') << i);
			}
		}
	}
};

struct h_node
{
	char data;
	int freq;
	h_node* left;
	h_node* right;
	// EOF is used as default for data instead of 0 (NULL in ASCII), this is for non-leaf nodes
	// A normal text file usually do not have NULL char but if it does, it may cause issues, 
	// EOF will never be in file only once and it is ignored
	h_node(char data = EOF, int freq = 0)
	{
		this->data = data;
		this->freq = freq;
		left = nullptr;
		right = nullptr;
	}
	~h_node()
	{
		erase(this);
	}
	void erase(h_node* cur)
	{
		h_node* l = cur->left;
		h_node* r = cur->right;
		cur->left  = nullptr;
		cur->right = nullptr;
		if (l == nullptr && r == nullptr)
			return;
		erase(l);
		erase(r);
		// free(cur);
	}
};

struct h_pq_node
{
	h_node* h_data;
	h_pq_node* next;
	h_pq_node(h_node* h_data)
	{
		this->h_data = h_data;
	}
};

struct h_pq
{
	h_pq_node* head;
	int length;
	h_pq()
	{
		head = nullptr;
		length = 0;
	}
	void pop_head()
	{
		if (head != nullptr)
		{
			h_pq_node* old_head = head;
			head = head->next;
			free(old_head);
			length--;
		}
	}
	void insert_at_freq(h_node* new_h_node)
	{
		length++;
		int f = new_h_node->freq;
		h_pq_node* new_node = (h_pq_node*)malloc(sizeof(h_pq_node));
		*new_node = h_pq_node(new_h_node);
		h_pq_node* cur_node = head;
		if (head == nullptr || (head->h_data->freq > f))
		{
			new_node->next = head;
			head = new_node;
			return;
		}
		while (cur_node->next != nullptr && cur_node->next->h_data->freq <= f)
		{
			cur_node = cur_node->next;
		}
		new_node->next = cur_node->next;
		cur_node->next = new_node;
	}
	h_node* operator[](int idx)
	{
		h_pq_node* cur_node = head;
		for (int i = 0; i < length-1 && i < idx; i++)
			cur_node = cur_node->next;
		if (cur_node == nullptr)
			return nullptr; // !!
		return cur_node->h_data; 
	}
	const h_node* operator[](int idx) const
	{
		h_pq_node* cur_node = head;
		for (int i = 0; i < length-1 && i < idx; i++)
			cur_node = cur_node->next;
		if (cur_node == nullptr)
			return nullptr; // !!
		return cur_node->h_data; 
	}
};

#endif
