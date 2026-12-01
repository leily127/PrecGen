# baseline

- bench_name: Mix-gramschmidt
- threshold: 1e-10
- status: ok
- source_path: /home/lilei/workspace/20260504/testset/test/ld_polybench_checksum_1e-10_Mix-gramschmidt_gramschmidt/gramschmidt.c
- source_copy_path: /home/lilei/workspace/20260504/EVAL/stage2/0004_1e-10_Mix-gramschmidt/baseline/gramschmidt.c
- full_config_path: /home/lilei/workspace/20260504/EVAL/stage2/0004_1e-10_Mix-gramschmidt/baseline/full_config_from_decision.json
- mixed_code_path: /home/lilei/workspace/20260504/EVAL/stage2/0004_1e-10_Mix-gramschmidt/baseline/full_config_from_decision.c
- source_result: 5.033103633276047
- source_time_s: 14.458093189983629
- mix_result: 5.033103633276047
- mix_time_s: 14.077238703495823
- speedup_vs_source: 0.026341958201767345
- relative_error: 0.0
- meets_threshold: True
- error: 

## Run settings

- requested_n_runs: 4
- effective_n_runs: 4
- requested_n_near_median: 2
- effective_n_near_median: 2
- requested_warmup_runs: 1
- effective_warmup_runs: 1
- source_near_median_indices: [2, 3]
- mix_near_median_indices: [1, 0]

## Probe runs

| index | role | phase | selected_near_median | time_s | parsed_result | stdout | returncode | error |
| ---: | --- | --- | --- | ---: | ---: | --- | ---: | --- |
| 0 | source | probe | False | 14.262510265922174 | 5.033103633276047 | 5.03310363327604687799 | 0 |  |

## Warmup runs

| index | role | phase | selected_near_median | time_s | parsed_result | stdout | returncode | error |
| ---: | --- | --- | --- | ---: | ---: | --- | ---: | --- |
| 0 | source | warmup | False | 13.982600928051397 | 5.033103633276047 | 5.03310363327604687799 | 0 |  |
| 1 | mix | warmup | False | 13.971583297941834 | 5.033103633276047 | 5.03310363327604687799 | 0 |  |

## Source n_runs records

| index | role | phase | selected_near_median | time_s | parsed_result | stdout | returncode | error |
| ---: | --- | --- | --- | ---: | ---: | --- | ---: | --- |
| 0 | source | measure | False | 14.291767817921937 | 5.033103633276047 | 5.03310363327604687799 | 0 |  |
| 1 | source | measure | False | 14.470818931935355 | 5.033103633276047 | 5.03310363327604687799 | 0 |  |
| 2 | source | measure | True | 14.456869225949049 | 5.033103633276047 | 5.03310363327604687799 | 0 |  |
| 3 | source | measure | True | 14.459317154018208 | 5.033103633276047 | 5.03310363327604687799 | 0 |  |

## Mix n_runs records

| index | role | phase | selected_near_median | time_s | parsed_result | stdout | returncode | error |
| ---: | --- | --- | --- | ---: | ---: | --- | ---: | --- |
| 0 | mix | measure | True | 14.080219222931191 | 5.033103633276047 | 5.03310363327604687799 | 0 |  |
| 1 | mix | measure | True | 14.074258184060454 | 5.033103633276047 | 5.03310363327604687799 | 0 |  |
| 2 | mix | measure | False | 14.025943234795704 | 5.033103633276047 | 5.03310363327604687799 | 0 |  |
| 3 | mix | measure | False | 14.104602102888748 | 5.033103633276047 | 5.03310363327604687799 | 0 |  |
