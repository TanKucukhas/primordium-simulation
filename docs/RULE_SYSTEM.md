# Primordium Rule System - Quick Start Guide

## Quick Start (Copy-Paste Commands)

```bash
# 1) Lint a rule
./build/rules_linter --rule rules/tests/test_photosynthesis_boost.yaml --schema rules/dsl.schema.json

# 2) Run sandbox simulation
./build/sim_sandbox --rule rules/tests/test_photosynthesis_boost.yaml --seeds 10 --ticks 6000 --output out/run_001

# 3) Judge the results
./build/judge --input out/run_001 --budget_ms 16.6 --out out/run_001/judge_report.json

# 4) Gatekeeper decision
./build/gatekeeper --report out/run_001/judge_report.json --complexity-max 10
```

## Pipeline Overview

The AI-driven rule evolution system consists of 5 components:

1. **DSL Schema** - Defines rule format with versioning, scope, caps
2. **Linter** - Token-based validation, complexity scoring
3. **Sandbox Sim** - Deterministic testing with shadow worlds
4. **Judge** - Enhanced metrics (EDI, PE, PH) with safety thresholds
5. **Gatekeeper** - Multi-layer veto system

## DSL Schema Specification

### Required Fields

```yaml
version: "1.0"                    # Schema version (major.minor)
rule_id: "my_rule"                # Unique identifier
intent: "Human readable purpose"  # Description
```

### Optional Fields

```yaml
scope: "global"                   # Target area: global, biome:pond, region:surface, species:predator
lifetime:                        # Time range for activation
  start_tick: 0
  end_tick: 864000
when:                            # Trigger conditions
  - signal: "temp_drop"
    threshold: ">= 2C"
    within_ms: 3000
cooldowns:                       # Prevent event spam
  when: 10000
affects:                         # Species modifications
  - species_selector: "tag:predator"
    modifiers:
      aggression: "+0.1"
    caps:
      aggression: "+0.2"
constraints:                     # Performance limits
  perf_budget_ms_per_tick: 1.0
  max_new_branches: 0
  revert_on: ["crash", "pop_extinction>0.8@60s"]
telemetry:                      # Required events
  must_emit_events: ["BloomStart", "PredationSpike"]
explain: "Human explanation"     # UI tooltip text
```

## Writing Rules

### Simple Parameter Tweak

```yaml
version: "1.0"
rule_id: "boost_photosynthesis"
intent: "Increase photosynthesis efficiency by 10%"
scope: "global"
affects:
  - species_selector: "tag:photosynthetic"
    modifiers:
      photosynthesis_rate: "+0.1"
    caps:
      photosynthesis_rate: "+0.2"
constraints:
  perf_budget_ms_per_tick: 1.0
telemetry:
  must_emit_events: ["BloomStart"]
explain: "Boosts photosynthetic organisms' energy production"
```

### Conditional Rule with Cooldown

```yaml
version: "1.0"
rule_id: "low_oxygen_adaptation"
intent: "Boost anaerobic metabolism when O2 < 20%"
scope: "biome:pond"
when:
  - signal: "chem_drop"
    channel: "O2"
    threshold: "< 20"
    within_ms: 5000
cooldowns:
  when: 10000
affects:
  - species_selector: "tag:anaerobic"
    modifiers:
      metabolism_efficiency: "+0.15"
constraints:
  perf_budget_ms_per_tick: 1.5
telemetry:
  must_emit_events: ["OxygenCrash", "RecoveryWindow"]
explain: "When oxygen drops, anaerobic organisms become more efficient"
```

## Metric Definitions

### Event Diversity Index (EDI)
- **Formula**: `-Σ(p_i * log(p_i)) / log(N)`
- **Range**: 0.0 to 1.0
- **Threshold**: ≥ 0.4
- **Interpretation**: Higher values indicate more diverse event types

### Population Evenness (PE)
- **Formula**: `1 - Σ|p_i - 1/S| / (2 * (S-1)/S)`
- **Range**: 0.0 to 1.0
- **Threshold**: 0.2 ≤ PE ≤ 0.8
- **Interpretation**: Balanced species distribution

### Performance Health (PH)
- **Values**: GREEN, YELLOW, RED
- **GREEN**: All performance criteria met
- **YELLOW**: Approaching limits
- **RED**: Performance issues detected

## Pipeline Workflow

```mermaid
graph TD
    A[Rule YAML] --> B[Linter]
    B --> C{Valid?}
    C -->|No| D[Fix Issues]
    D --> A
    C -->|Yes| E[Sandbox Sim]
    E --> F[Judge]
    F --> G[Gatekeeper]
    G --> H{Accept?}
    H -->|No| I[Reject Rule]
    H -->|Yes| J[Deploy Rule]
```

## Debugging Failed Rules

### Common Linter Issues

1. **Missing cooldowns**: Add `cooldowns.when` for frequent triggers
2. **Invalid ranges**: Use format `"0.05..0.10"` for energy_steal
3. **Caps exceeded**: Ensure modifier values don't exceed caps
4. **Forbidden APIs**: Remove I/O, RNG, memory operations

### Common Judge Failures

1. **EDI < 0.4**: Add more event types, use cooldowns
2. **PE out of range**: Check reproduction rates, predation balance
3. **PH not GREEN**: Optimize performance, check for crashes

### Common Gatekeeper Rejections

1. **Cascading failures**: Rule causes mass die-offs across seeds
2. **No story signals**: Missing telemetry events
3. **Complexity too high**: Simplify rule logic

## Performance Budgets

- **P95 tick time**: < 16.6ms (60 FPS)
- **Memory slope**: < 0.1 MB/tick
- **Complexity score**: ≤ 10
- **Event throughput**: > 50 events per simulation

## Complexity Scoring

Score calculated from:
- Base complexity: 1
- When conditions: +1 each
- Affects count: +1 each
- Interactions: +2 each
- Nested conditions: +1 each

**Maximum**: 10 points

## Best Practices

1. **Start simple**: Begin with parameter tweaks
2. **Use cooldowns**: Prevent event spam
3. **Set caps**: Limit modifier effects
4. **Test thoroughly**: Use multiple seeds
5. **Monitor performance**: Stay within budgets
6. **Explain clearly**: Write good intent and explain fields

## Troubleshooting

### Rule not loading
- Check YAML syntax
- Validate against schema
- Ensure all required fields present

### Simulation crashes
- Check for NaN/Inf values
- Verify performance budgets
- Review constraint settings

### Poor metrics
- Increase simulation time
- Add more event types
- Check species balance
- Optimize performance

## Advanced Features

### Shadow World Testing
Rules are tested in parallel worlds before deployment to prevent crashes.

### Hot Reload
Rules can be updated at runtime with automatic validation.

### Cross-Platform Determinism
Same seed produces identical results across Linux and macOS.

### Event Causal Chains
Events track their causes for better story generation.

## Support

For issues or questions:
1. Check this documentation
2. Review example rules in `rules/tests/`
3. Run linter with verbose output
4. Check CI logs for detailed error messages
