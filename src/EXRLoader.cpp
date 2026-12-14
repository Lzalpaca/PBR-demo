#include <EXRLoader.h>

#include <OpenEXR/ImfRgbaFile.h>
#include <OpenEXR/ImfRgba.h>
#include <OpenEXR/ImfArray.h>

HDRImage EXRLoader::LoadEXR(const std::string& path)
{
    HDRImage image{};

    try
    {
        OPENEXR_IMF_NAMESPACE::RgbaInputFile file(path.c_str());

        IMATH_NAMESPACE::Box2i dw = file.dataWindow();

        image.width = dw.max.x - dw.min.x + 1;
        image.height = dw.max.y - dw.min.y + 1;

        OPENEXR_IMF_NAMESPACE::Array2D<OPENEXR_IMF_NAMESPACE::Rgba> pixels;
        pixels.resizeErase(image.height, image.width);

        file.setFrameBuffer(&pixels[0][0] - dw.min.x - dw.min.y * image.width, 1, image.width);
        file.readPixels(dw.min.y, dw.max.y);

        image.data.resize(static_cast<size_t>(image.width) * image.height * 3);

        for (int y = 0; y < image.height; ++y)
        {
            // OpenEXR stores rows top-to-bottom, while OpenGL texture row 0 is v=0
            int flippedY = image.height - 1 - y;
            for (int x = 0; x < image.width; ++x)
            {
                size_t index = (static_cast<size_t>(flippedY) * image.width + x) * 3;
                const auto& pixel = pixels[y][x];

                float r = static_cast<float>(pixel.r);
                float g = static_cast<float>(pixel.g);
                float b = static_cast<float>(pixel.b);

                // Half conversion can turn very bright HDR values into Inf; Inf/NaN would
                // propagate through the IBL convolution and appear as black noise.
                if (!(r >= 0.0f)) r = 0.0f; else if (r > 60000.0f) r = 60000.0f;
                if (!(g >= 0.0f)) g = 0.0f; else if (g > 60000.0f) g = 60000.0f;
                if (!(b >= 0.0f)) b = 0.0f; else if (b > 60000.0f) b = 60000.0f;

                image.data[index + 0] = r;
                image.data[index + 1] = g;
                image.data[index + 2] = b;
            }
        }
    }
    catch (const std::exception& e)
    {
        std::cerr << "EXR Loading Failed: " << e.what() << std::endl;
        throw;
    }

    return image;
}

GLuint EXRLoader::LoadHDRTexture(const std::string& path)
{
    HDRImage image = LoadEXR(path);

    GLuint hdrTexture;
    glGenTextures(1, &hdrTexture);
    glBindTexture(GL_TEXTURE_2D, hdrTexture);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB16F, image.width, image.height, 0, GL_RGB, GL_FLOAT, image.data.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glBindTexture(GL_TEXTURE_2D, 0);

    return hdrTexture;
}
