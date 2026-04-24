# Changelog
All notable changes to Asas Server will be documented here.
Format follows [Keep a Changelog](https://keepachangelog.com/en/1.0.0/)

---

## [Unreleased]

### Fixed
- Data loss in asas_wait: full data union now copied correctly
- Parameter typo: flage renamed to flags in asas_control
- Variable typo: n_reddy renamed to n_ready in asas_wait
- Missing upper-bound validation for max_events in asas_create
- Memory leak during pool reset in asas_mem_control
- Input validation added to config parser for malformed entries

### Added
- Comprehensive test suite: unit, security, edge case, and performance tests
- Test infrastructure: organized tests/ directory with Makefile runner

### Security
- VULN-001: Addressed large_blocks leak on memory pool reset
- VULN-002: Config parser now validates value pointer after delimiter split
