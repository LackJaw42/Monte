The crate textures come from Joey de Vries' [LearnOpenGL lighting maps example](https://learnopengl.com/Lighting/Lighting-maps).

- [container2.png](https://github.com/JoeyDeVries/LearnOpenGL/blob/master/resources/textures/container2.png) supplies the base color.
- [container2_specular.png](https://github.com/JoeyDeVries/LearnOpenGL/blob/master/resources/textures/container2_specular.png) controls the strength of the highlights on the metal trim.

## PBR scene

Monte loads the [Damaged Helmet mesh and five maps](DamagedHelmet/README.md) using Assimp for geometry and stb_image for textures. Debian builds require the libassimp-dev package.

The file studio.hdr is the 1K HDR panorama from [Studio Small 08 on Poly Haven](https://polyhaven.com/a/studio_small_08), distributed under [CC0](https://polyhaven.com/license). Monte filters it once at startup for diffuse lighting and rough reflections.
