# Cottage Model and Textures

This directory contains the attribution and acquisition information for the
Cottage model used by the project. The model files and their textures are not
required to be committed to the public GitHub repository.

## Acquisition

Download the asset from the original source:

- [Free3D - Game-ready Cottage Free](https://free3d.com/3d-model/gameready-cottage-free-163528.html)

After downloading and extracting the asset, place the required OBJ/MTL files
and texture directories in the locations expected by the application:

```text
data/clean/Cottage_FREE.obj
data/clean/Cottage_FREE.mtl
data/dirt/Cottage_FREE.obj
data/dirt/Cottage_FREE.mtl
```

The application currently selects the clean variant. The dirt variant can be
selected by changing the model path in `src/main.cpp`.

## Usage terms

The author's included `README.pdf` states that the free model may be used for
any purpose except resale. The model and its textures must not be sold as a
standalone asset. Keep the original documentation with any local copy and
review the source page before redistributing the asset.

This project uses the model as part of an OpenGL rendering demonstration. The
asset remains the property of its original author and is not relicensed by
this project.

