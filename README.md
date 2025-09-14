# Bloom Filter Based Encrypted Data Skipping
This repository contains the source code for a novel data skipping scheme for encrypted data. Data skipping is the act of skipping data deemed irrelevant for a query. Our novel scheme uses Bloom filters to enable efficient and significantly more secure data skipping compared to existing schemes like Order Preserving Encryption (OPE) and Order Revealing Encryption (ORE). Below you will find the abstract of this thesis which briefly introduces the premise of BF-EDS.    

### Abstract
In this thesis, we introduce the notion of Encrypted Data Skipping (EDS), as well as a novel Bloom filter based EDS scheme (BF-EDS). Our novel scheme encrypts just the metadata in such a way that range predicates can still be evaluated, allowing for efficient data skipping while leaking significantly less information compared to existing schemes like Order Preserving Encryption (OPE) and Order Revealing Encryption (ORE). To the best of our knowledge, no research has been done on encrypting just metadata to allow for predicate evaluation, while keeping the data itself encrypted using fast AES encryption schemes. Additionally, we add mapping functions to support signed, unsigned, NULL and string values, increasing the usefulness of BF-EDS. We integrate BF-EDS in DuckDB Iceberg and perform extensive evalua- tions using both custom and TPC-H benchmarks, as well as a comparison with an ORE based EDS implementation. Our evaluation shows BF-EDS incurs an overhead between 1.15 and 1.4x when querying compared to plaintext, while sig- nificantly outperforming ORE by 1.8x. Additionally, ciphertexts are generated 135x faster compared to ORE, making BF-EDS better suited for write-heavy applications.

## Performance
### BF-EDS Versus Plaintext
<img src="img/mean_query_duration_comparison.jpg" alt="Mean manifest query duration comparison between regular Iceberg and Iceberg using BF-EDS." style="width: 50%; display: block;">
Compared to regular/plaintext Iceberg our BF-EDS scheme incurs an overhead of around 1.4x.

### TPC-H Query 6
<img src="img/tpch_q6_duration_comparison-1.jpg" alt="Mean manifest query duration comparison between regular Iceberg and Iceberg using BF-EDS." style="width: 50%; display: block;">
Benchmarking using query 6 from the TPC-H benchmark at various scale factors our BF-EDS scheme incurs, on average, a 1.15x overhead compared to plaintext TPC-H. This smaller overhead can be attributed to the large return size of query 6 which might lead to increased work overlap with our scheme whereas the plaintext implementation becomes blocked and has to wait. 

### BF-EDS Versus Order Revealing Encryption
<img src="img/ORE_query_duration_comparison-1.jpg" alt="Mean manifest query duration comparison between regular Iceberg and Iceberg using BF-EDS." style="width: 50%; display: block;">
Compared to Order Revealing Encryption (ORE), a less-secure scheme which can be used for encrypted data skipping, BF-EDS performs 1.8x better. Additionally, ciphertext generation is 135x faster.

## Source Code
The distinct parts that make up the BF-EDS scheme can be found in the `src` directory. Unit tests and benchmarks used to test and benchmark this code are in the `tests` and `benchmarks` directories respectively.

### DuckDB Iceberg Implementation
BF-EDS has been implemented in the DuckDB Iceberg extension as a proof-of-concept to show the usefulness of BF-EDS. This branch can be found in the forked repository [here](https://github.com/thijsheijden/duckdb-iceberg/tree/bloom_filters). This implementation is very rudimentary and hacky, with much room for improvement both in style and performance.