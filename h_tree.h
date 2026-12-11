#ifndef H_TREE_H
#define H_TREE_H
#include <algorithm>
#include <cstdlib>
#include <cstdio>
#include "h_const.h"
#include "h_atom.h"
using namespace std;

struct h_tree
{
	h_node* head;
	h_tree()
	{
		head = (h_node*)malloc(sizeof(h_node));
		*head = h_node();
	}
	void build_tree(h_node** node_table)
	{
		// Find all non-null nodes and put them priority queue (compared by freq)
		h_pq pq = h_pq();
		for (int i = 0, j = 0; i < POSSIBLE_CHARS; i++)
		{
			if (node_table[i] != nullptr)
			{
				pq.insert_at_freq(node_table[i]);
				j++;
			}
		}

		// Find head by applying huffman algorithm:
		// get 2 least frequent nodes into one node
		// remove the 2 nodes and add combined node
		while (pq.length > 1)
		{
			h_node* combined = (h_node*)malloc(sizeof(h_node));
			*combined = h_node();
			combined->freq = (pq[0])->freq + pq[1]->freq;
			combined->left = (pq[0]);
			combined->right = (pq[1]);
			pq.pop_head();
			pq.pop_head();
			pq.insert_at_freq(combined);
		}

		// First (and only remaining) in list is the head of tree
		head = (pq[0]);

		// Special case where only one character exists in file
		// needs to put a parent to stay consistant with idea of
		// left edge=0, right edge=1, so head->data would be EOF
		if (head->data != EOF)
		{
			h_node* new_head = (h_node*)malloc(sizeof(h_node));
			*new_head = h_node();
			new_head->left = head;
			head = new_head;
		}
	}

	code** transverse_tree(h_node* cur_node, int length, code* prev_code, char next, code** code_table)
	{
		if (cur_node == nullptr)
			return code_table;
		code* cur_code = (code*)malloc(sizeof(code));
		*cur_code = code();
		if (length) // not head node
		{
			cur_code->translated = (char*)malloc((length+1)*sizeof(char));
			cur_code->translated[length] = 0;
			for (int i = 0; i < length-1; i++)
				(cur_code->translated)[i] = (prev_code->translated)[i];
			cur_code->translated[length-1] = next;
			cur_code->translated_length = length;
			cur_code->find_bits();
			if (cur_node->data != EOF)
			{
				 // prev_code (parent) is copied except last bit, which is next
				cur_code->original = cur_node->data;
				code_table[(int)(cur_node->data)] = cur_code;
			}
		}
		transverse_tree(cur_node->left,  length+1, cur_code, '0', code_table);
		transverse_tree(cur_node->right, length+1, cur_code, '1', code_table);
		if (cur_node->data == EOF)
			free(cur_code);
		return code_table;
	}

	code** transverse_tree(code** code_table)
	{
		return transverse_tree(head, 0, nullptr, '0', code_table);
	}
};

#endif
