# Primordium Metrics Guide

## Overview

The Primordium rule evaluation system uses three primary metrics to assess rule quality:

1. **Event Diversity Index (EDI)** - Measures variety of event types
2. **Population Evenness (PE)** - Measures species distribution balance
3. **Performance Health (PH)** - Measures system performance and stability

## Event Diversity Index (EDI)

### Formula
```
EDI = -Σ(p_i * log(p_i)) / log(N)
```
Where:
- `p_i` = proportion of events of type i
- `N` = total number of event types
- `log` = natural logarithm

### Range
- **0.0**: All events of same type (worst)
- **1.0**: Perfect diversity (best)

### Threshold
- **Minimum**: 0.4
- **Target**: 0.6+

### Interpretation

**EDI < 0.4**: "Usually means you're stuck with 2 event types. Solution: add trigger variety, use cooldowns to prevent spam."

**Common causes of low EDI:**
- Rule only triggers one type of event
- Missing cooldowns cause event spam
- Insufficient simulation time
- Rule scope too narrow

**Solutions:**
- Add more `when` conditions with different signals
- Include `cooldowns.when` to prevent spam
- Increase simulation ticks
- Use broader `scope` (global vs species-specific)

### Example Calculation
```
Events: {BloomStart: 40, OxygenCrash: 30, PredationSpike: 20, MassDieOff: 10}
Total: 100 events, 4 types

p_BloomStart = 40/100 = 0.4
p_OxygenCrash = 30/100 = 0.3
p_PredationSpike = 20/100 = 0.2
p_MassDieOff = 10/100 = 0.1

Entropy = -(0.4*log(0.4) + 0.3*log(0.3) + 0.2*log(0.2) + 0.1*log(0.1))
        = -(-0.367 - 0.361 - 0.322 - 0.230)
        = 1.280

Max entropy = log(4) = 1.386
EDI = 1.280 / 1.386 = 0.92 (excellent!)
```

## Population Evenness (PE)

### Formula
```
PE = 1 - Σ|p_i - 1/S| / (2 * (S-1)/S)
```
Where:
- `p_i` = proportion of population for species i
- `S` = total number of species
- `|p_i - 1/S|` = absolute difference from even distribution

### Range
- **0.0**: Single species dominance (worst)
- **1.0**: Perfect evenness (best)

### Threshold
- **Minimum**: 0.2
- **Maximum**: 0.8
- **Target**: 0.4-0.6

### Interpretation

**PE < 0.2**: "Single species dominance or extinction cascade. Check reproduction rates and predation balance."

**PE > 0.8**: "Population may be too evenly distributed - check predation balance."

**Common causes of poor PE:**
- Single species outcompeting others
- Extinction cascade (one species dies, others follow)
- Reproduction rates too high/low
- Predation balance off

**Solutions:**
- Adjust reproduction rates in rule modifiers
- Balance predator/prey relationships
- Add species-specific constraints
- Check for extinction events

### Example Calculation
```
Species: {cilius_minor: 60, predator_alpha: 30, grazer_beta: 10}
Total: 100, S = 3, Expected per species = 33.33

p_cilius = 60/100 = 0.6
p_predator = 30/100 = 0.3  
p_grazer = 10/100 = 0.1

Deviations:
|cilius - 1/3| = |0.6 - 0.333| = 0.267
|predator - 1/3| = |0.3 - 0.333| = 0.033
|grazer - 1/3| = |0.1 - 0.333| = 0.233

Sum of deviations = 0.267 + 0.033 + 0.233 = 0.533
PE = 1 - 0.533 / (2 * 2/3) = 1 - 0.533 / 1.333 = 1 - 0.4 = 0.6 (good!)
```

## Performance Health (PH)

### Values
- **GREEN**: All performance criteria met
- **YELLOW**: Approaching limits
- **RED**: Performance issues detected

### GREEN Criteria (All must be true)
- P95 tick time < budget (16.6ms for 60 FPS)
- No crashes detected
- No NaN/Inf values
- Memory slope ≤ 0.1 MB/tick
- Event loop P95 < 30% of budget

### YELLOW Criteria
- P95 tick time < 50% of budget
- Memory slope ≤ 0.05 MB/tick
- Event loop P95 < 20% of budget

### RED Criteria (Any true)
- P95 tick time ≥ budget
- Crash detected
- NaN/Inf detected
- Memory slope > 0.1 MB/tick
- Event loop P95 ≥ 30% of budget

### Interpretation

**PH not GREEN**: "Performance issue or crash. Check p95 tick time, memory growth, NaN detection."

**Common causes of poor PH:**
- Rule too complex (high complexity score)
- Inefficient algorithms
- Memory leaks
- Infinite loops
- NaN propagation

**Solutions:**
- Simplify rule logic
- Reduce complexity score
- Add performance constraints
- Check for infinite loops
- Validate all calculations

## Additional Metrics

### Memory Slope
- **Formula**: Rate of memory growth per tick
- **Threshold**: ≤ 0.1 MB/tick
- **Interpretation**: Indicates potential memory leaks

### Event Throughput
- **Formula**: Events per second
- **Threshold**: > 50 events per simulation
- **Interpretation**: Indicates rule activity level

### Species Count
- **Minimum**: 2 species
- **Target**: 3-5 species
- **Interpretation**: Ecosystem diversity

## Metric Interactions

### EDI vs PE
- High EDI + Low PE: Many event types but single species dominance
- Low EDI + High PE: Few event types but balanced species
- Both low: Rule may be too simple or ineffective
- Both high: Well-balanced, complex ecosystem

### PH vs Others
- Good EDI/PE + Poor PH: Rule works but too expensive
- Poor EDI/PE + Good PH: Rule efficient but ineffective
- All good: Ideal rule
- All poor: Rule needs complete redesign

## Debugging Strategies

### Low EDI
1. Check event types in telemetry
2. Add more trigger conditions
3. Use cooldowns to prevent spam
4. Increase simulation time

### Poor PE
1. Check species population counts
2. Balance reproduction rates
3. Adjust predation relationships
4. Prevent extinction cascades

### Poor PH
1. Profile tick times
2. Check memory usage
3. Validate all calculations
4. Simplify rule logic

## Best Practices

### For High EDI
- Use multiple trigger conditions
- Include cooldowns
- Target different event types
- Use broader scope

### For Good PE
- Balance species interactions
- Prevent dominance
- Avoid extinction cascades
- Monitor population trends

### For Green PH
- Keep complexity low
- Use efficient algorithms
- Monitor performance budgets
- Test with sanitizers

## Metric Targets by Rule Type

### Simple Parameter Tweak
- EDI: 0.4-0.6
- PE: 0.3-0.7
- PH: GREEN

### Complex Ecosystem Rule
- EDI: 0.6-0.8
- PE: 0.4-0.6
- PH: GREEN

### Performance-Critical Rule
- EDI: 0.4+
- PE: 0.2-0.8
- PH: GREEN (strict)

## Monitoring and Alerts

### Automatic Alerts
- EDI < 0.3: Critical
- PE < 0.1 or > 0.9: Critical
- PH = RED: Critical
- Memory slope > 0.2: Warning

### Manual Review
- EDI 0.3-0.4: Review event diversity
- PE 0.1-0.2 or 0.8-0.9: Review species balance
- PH = YELLOW: Monitor performance

## Conclusion

These metrics work together to ensure rules create:
1. **Diverse ecosystems** (high EDI)
2. **Balanced populations** (good PE)
3. **Stable performance** (green PH)

A rule that scores well on all three metrics is likely to create an engaging, stable, and performant simulation experience.
