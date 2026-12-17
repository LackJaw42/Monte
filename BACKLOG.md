# After v1.0

- Measure sparse animation before adding partial SSBO updates. The current path uploads all model matrices whenever a pose changes.
- Compare multi-draw across several meshes sharing compatible state. The helmet grid isolates command overhead for one mesh.
- Rotate benchmark path order and sample GPU clocks to estimate order and thermal effects.
