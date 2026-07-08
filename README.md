# Versioned File Indexer

## Overview

This project is a simple text dataset analyzer implemented in C++. The program reads a text file, extracts words from it, and stores how many times each word appears. One of the main goals of this project is to handle large files efficiently. Instead of loading the entire dataset into memory, the file is read in small chunks using a fixed size buffer. This helps keep the memory usage low even when the dataset is large.

While reading the file, the program separates words from the text, converts them to lowercase, and stores their frequencies. Each dataset is associated with a version name so that multiple datasets can be compared later. The program also supports a few useful queries such as checking how many times a word appears, finding the most frequent words, and comparing word counts between two dataset versions.

The idea behind this project is to simulate how simple indexing systems work when dealing with large log files or datasets. Many real world systems need to analyze large text data efficiently, and this project demonstrates a simplified approach to solving that problem using C++.

The program focuses on two important aspects: efficient file processing and structured data storage. By combining buffered file reading with hash map based indexing, the system is able to process large datasets while still providing fast query responses.

## Features

Some of the main features of the program are:

- Reads large files using a fixed size buffer
- Extracts only alphanumeric words from the dataset
- Converts all words to lowercase to avoid case mismatch
- Stores word frequencies using hash maps
- Supports multiple versions of datasets
- Allows different types of queries on the indexed data
- Efficient handling of words that may be split across buffer boundaries
- Simple command line interface for running queries
- Modular code structure for easier extension and maintenance


## Program Design

The program is divided into different classes so that each part handles a specific task.

A reader interface is used to define how input is read. Different implementations of this reader can be used depending on the source of the input. For example, one reader reads data from a file using a buffer, while another can read data from a string. This abstraction makes the system flexible because the indexing logic does not depend on where the data is coming from. New input sources can be added later without modifying the rest of the program.

The word frequencies are managed by a class called `VersionedIndex`. This class stores the word counts for each dataset version and also handles the queries.

Internally, the program uses hash maps to store frequency counts. Hash maps provide fast insertion and lookup operations, which makes them suitable for indexing large numbers of words. By separating these responsibilities into different classes, the code becomes easier to understand and maintain. The modular design also makes it possible to improve individual components such as the tokenizer or the query processor without affecting the rest of the system.


## Requirements

To compile and run the program you need:

- A C++ compiler supporting **C++14 or later**
- GCC, Clang, or MSVC
- Basic knowledge of running programs from the command line
- A dataset text file for testing the indexing and query system


## Compilation

You can compile the program using the following command:

g++ -std=c++14 analyzer.cpp -o analyzer

After compilation, an executable named `analyzer` will be created.

Make sure the compiler supports the required C++ standard. Most modern compilers such as GCC or Clang support C++14 without additional configuration.


## Example Usage

### Word Query

This query returns how many times a word appears in a specific dataset version.

./analyzer --file test_logs.txt --version v1 --buffer 512 --query word --word error

Example output:

Version : v1  
Word    : error  
Count   : 42

### Top-K Query

This query returns the most frequent words in the dataset.

./analyzer --file test_logs.txt --version v1 --buffer 512 --query top --top 10

Example output:

Top 10 words  
error : 102  
system : 87  
user : 65  

### Diff Query

This query compares how many times a word appears in two different dataset versions.

./analyzer --file1 test_logs.txt --version1 v1 --file2 verbose_logs.txt --version2 v2 --buffer 512 --query diff --word error

Example output:

Version v1 count : 30  
Version v2 count : 45  
Difference       : 15

## Command Line Arguments

The program supports the following command line arguments:

--file       Input dataset file  
--file1      First dataset file (for diff query)  
--file2      Second dataset file (for diff query)

--version    Version name of the dataset  
--version1   Version name of the first dataset  
--version2   Version name of the second dataset

--buffer     Buffer size in KB (256 – 1024)

--query      Type of query (word, top, diff)

--word       Word used in queries  
--top        Number of top frequent words to return

## Assumptions

- Words are considered to be sequences of alphanumeric characters.
- Word comparison is case-insensitive.
- The buffer size should be between **256 KB and 1024 KB**.
- The dataset files must exist and be accessible.
- Supported query types are **word**, **top**, and **diff**.
- If `--top` is not provided, the default value used is **10**.
- If `--buffer` is not provided, the default buffer size is **512 KB**.
- The program assumes that dataset files are plain text files.
- Extremely large datasets may take longer to index depending on system performance.
