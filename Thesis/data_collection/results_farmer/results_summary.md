# SoCFA field validation results

## Crop condition: system vs. field rating (objectives 3 and 4)

Observations with a field rating: **18**  
Field rating distribution: Healthy 5, Moderate 6, Poor 7

| Method | n | Accuracy | Cohen's kappa | Macro F1 |
|---|---|---|---|---|
| Final result (soil + drone) | 0 | – | – | – |
| Drone (NDVI + CNN) | 18 | 83.3% | 0.749 | 81.8% |
| NDVI only (NoIR) | 18 | 61.1% | 0.397 | 48.2% |
| CNN only (RGB) | 18 | 66.7% | 0.509 | 54.2% |
| Soil only (sensor nodes) | 0 | – | – | – |

Kappa: < 0.20 slight · 0.21–0.40 fair · 0.41–0.60 moderate · 0.61–0.80 substantial · > 0.80 almost perfect agreement (Landis & Koch, 1977).

## NDVI agreement

| Comparison | n | Pearson r | Mean abs. difference |
|---|---|---|---|
| Camera NDVI vs. LCC reading | 0 | – | – |
| Camera NDVI vs. Sentinel-2 NDVI | 0 | – | – |
| Camera NDVI vs. handheld NDVI meter | 0 | – | – |

_sensor_reference_log.csv has no rows yet._
