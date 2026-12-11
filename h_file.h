#ifndef H_FILE_H
#define H_FILE_H
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include "h_const.h"
#include "h_atom.h"
#include "h_tree.h"
using namespace std;

struct h_file
{
	ifstream i_file;
	ofstream o_file;
	char* filename;
	int mode;

	char* msg;
	size_t msg_size;
	int unique_chars;

	h_node** node_table;
	code** code_table;
	h_tree tree;

	h_file(char* filename, int mode = UNKNOWN_MODE)
	{
		this->filename = filename;
		this->mode = mode;
		node_table = (h_node**)malloc(POSSIBLE_CHARS*sizeof(h_node*));
		code_table = (code**)malloc(POSSIBLE_CHARS*sizeof(code*));
		for (int i = 0; i < POSSIBLE_CHARS; i++)
		{
			node_table[i] = nullptr;
			code_table[i] = nullptr;
		}
		parse_file();
	}

	~h_file()
	{
		for (int i = 0; i < POSSIBLE_CHARS; i++)
		{
			free(node_table[i]);
			free(code_table[i]);
		}
		free(node_table);
		free(code_table);
	}

	int parse_file()
	{
		// Open file and make sure it can be opened
		i_file.open(filename);
		if (!i_file)
		{
			cerr << "File '" << filename << "' could not open!\n";
			return BAD_FILE;
		}

		// Find msg_size
		i_file.seekg(0, ios::end);
		msg_size = i_file.tellg();
		i_file.seekg(0);

		// Specify mode if unknown and compress or decompress accordingly
		if (mode == UNKNOWN_MODE)
			mode = i_file_is_compressed() ? DECOMPRESSION_MODE : COMPRESSION_MODE;
		if (mode == COMPRESSION_MODE)
			return compress_file();
		else if (mode == DECOMPRESSION_MODE)
		{
			if (!i_file_is_compressed()) // File is already decompressed
			{
				cerr << "File '" << filename << "' is not compressed!\n";
				i_file.close();
				return ALREADY_DECOMPRESSED;
			}
			else
			{
				cout << "Decompression not implemeted yet :(\n";
			}
		}
		return OK_FILE;
	}

	int compress_file()
	{
		if (i_file_is_compressed()) // Compressed files do not have to be compressed again
		{
			cerr << "File '" << filename << "' is already compressed!\n";
			i_file.close();
			return ALREADY_COMPRESSED;
		}
		else if (msg_size == 0) // empty files cannot be compressed
		{
			cerr << "File '" << filename << "' is an empty file, nothing to compress!\n"; 
			i_file.close();
			return EMPTY_FILE;
		}
		else
		{
			index_file();
			tree = h_tree();
			tree.build_tree(node_table);
			tree.transverse_tree(code_table);
			print_codes();
			create_compressed_msg();
		}
		return OK_FILE;
	}

	// Uses MAGIC_BYTES which are signed in compressed files
	bool i_file_is_compressed()
	{
		// Using peek instead of getting characters to not need to
		// close and open file
		char* first_bytes = (char*)malloc(MAGIC_SIZE*sizeof(char));
		for (int i = 0; i < MAGIC_SIZE; i++)
		{
			i_file.seekg(i);
			first_bytes[i] = i_file.peek();
		}
		i_file.seekg(0);
		bool ret = (*first_bytes == *MAGIC_BYTES);
		free(first_bytes);
		return ret;
	}

	void index_file()
	{
		// Buffer for file input
		size_t buffer_size = msg_size;
		if (buffer_size > MAX_BUFFER)
			buffer_size = MAX_BUFFER;
		char* buffer = (char*)malloc(buffer_size*sizeof(char));

		// Fill data of node_table and find number of unique chars
		unique_chars = 0;
		i_file.seekg(0);
		while (i_file.read(buffer, buffer_size))
		{
			for (size_t i = 0; i < buffer_size; i++)
			{
				int cur_ascii = (int)buffer[i];
				if (node_table[cur_ascii] == nullptr) // add node if does not exist
				{
					node_table[cur_ascii] = (h_node*)malloc(sizeof(h_node));
					*(node_table[cur_ascii]) = h_node(buffer[i]);
					unique_chars++;
				}
				(node_table[cur_ascii])->freq++;
			}
		}

		i_file.close();
		i_file.open(filename);
		i_file.seekg(0);
		free(buffer);
	}

	void print_codes()
	{
		for (int i = 0; i < POSSIBLE_CHARS; i++)
			if (code_table != nullptr && code_table[i] != nullptr && code_table[i]->translated != nullptr)
				cout << hex << showbase << i << " '" << (char)i << "' : " << code_table[i]->translated << "\n";
	}

	// To create the actual compressed file we 
	void create_compressed_msg()
	{
		ofstream o_file;
		// output filename = input filename + extension, so malloc both lengths + 1 for strcat/strcpy
		char* s = (char*)malloc((strlen(filename)+strlen(EXTENSION)+1)*sizeof(char));
		strcpy(s, strcat(filename, EXTENSION));
		o_file.open(s);
		o_file.write(MAGIC_BYTES, MAGIC_SIZE);
		free(s);

		// Put metadata about each char:
		// first byte is the char itself
		// second byte is number of bits it is represented in
		// third byte is the code (padded with zeroes)
		for (int i = 0; i < POSSIBLE_CHARS; i++)
		{
			if (code_table[i] != nullptr)
			{
				o_file.write(&code_table[i]->original, 1);
				o_file.write(&code_table[i]->translated_length, 1);
				o_file.write(&code_table[i]->bits, 1);
			}
		}

		const char* startmsg = "-START--MESSAGE-";
		o_file.write(startmsg, 16);
		// Buffer for file input and output
		size_t buffer_size = msg_size;
		if (buffer_size > MAX_BUFFER)
			buffer_size = MAX_BUFFER;
		char* i_buffer = (char*)malloc(buffer_size*sizeof(char));
		char* o_buffer = (char*)malloc(buffer_size*sizeof(char));
		for (size_t i = 0; i < buffer_size; i++)
			o_buffer[i] = 0;

		i_file.seekg(0);
		size_t bit_count = 0;
		size_t bytes = 0;
		while (i_file.read(i_buffer, buffer_size))
		{
			for (size_t i = 0; i < buffer_size; i++)
			{
				char cur_letter = i_buffer[i];
				char* cur_code = code_table[(int)cur_letter]->translated;
				cout << "(" << cur_letter << "=)" << cur_code << " ";
				for (size_t j = 0; cur_code[j] != 0; j++)
				{
					int bit_value = cur_code[j]-'0';
					o_buffer[bytes] |= (bit_value << (7-bit_count));
					bit_count++;
					if (bit_count == 8)
					{
						bytes++;
						bit_count = 0;
						if (bytes == buffer_size)
						{
							o_file.write(o_buffer, buffer_size);
							for (size_t k = 0; k < buffer_size; k++)
								o_buffer[k] = 0;
						}
					}
				}
			}
		}
		char bit_padding = (8-bit_count)%8;
		if (bit_count)
			o_file.write(o_buffer, bytes+1);
		o_file.write(&bit_padding, 1);
		cout << endl;
		free(i_buffer);
		free(o_buffer);
	}
};

#endif
