#include <windows.h>
#include <iostream>
#include <fstream>
#include <vector>
#include <thread>
#include <chrono>

#pragma pack(push, 1) // без пробелов
struct BMPHeader {
    char signature[2]; //  "BM" 
    uint32_t fileSize;
    uint32_t reserved;
    uint32_t dataOffset; //Смещение до начала пикселей
    uint32_t headerSize;
    int32_t width;
    int32_t height;
    uint16_t planes;
    uint16_t bitsPerPixel;
    uint32_t compression;
    uint32_t imageSize;
    int32_t xPixelsPerMeter;
    int32_t yPixelsPerMeter;
    uint32_t colorsUsed;
    uint32_t importantColors;
};
#pragma pack(pop)

struct Pixel {
     // BGR
    uint8_t b, g, r;
};

class SimpleBMP 
{
public:
    BMPHeader header; //заголовок файла
    std::vector<Pixel> pixels;
    int width, height;

    bool load(const char* filename) 
    {
        std::ifstream file(filename, std::ios::binary);
        if (!file) return false;

        file.read((char*)&header, sizeof(header));

        if (header.signature[0] != 'B' || header.signature[1] != 'M') 
        { // читаем заголовок
            std::cout << "Not a BMP file!" << std::endl;
            return false;
        }

        width = header.width;
        height = abs(header.height);
        // идем к началу пикселей
        file.seekg(header.dataOffset, std::ios::beg);

        pixels.resize(width * height);

        int rowSize = (width * 3 + 3) & ~3; // Выровненный размер строки
        std::vector<uint8_t> row(rowSize);

        for (int y = 0; y < height; y++) 
        {
            file.read((char*)row.data(), rowSize);
            for (int x = 0; x < width; x++) 
            {
                pixels[y * width + x] = 
                {
                    row[x * 3],
                    row[x * 3 + 1],
                    row[x * 3 + 2]
                };
            }
        }

        return true;
    }

    bool save(const char* filename) 
    {
        std::ofstream file(filename, std::ios::binary);
        if (!file) return false;

        file.write((char*)&header, sizeof(header));

        file.seekp(header.dataOffset, std::ios::beg);

        int rowSize = (width * 3 + 3) & ~3;
        std::vector<uint8_t> row(rowSize, 0);

        for (int y = 0; y < height; y++) 
        {
            for (int x = 0; x < width; x++) 
            {
                Pixel p = pixels[y * width + x];
                row[x * 3] = p.b;
                row[x * 3 + 1] = p.g;
                row[x * 3 + 2] = p.r;
            }
            file.write((char*)row.data(), rowSize);
        }

        return true;
    }

    void blurPixel(int x, int y, std::vector<Pixel>& result) 
    { // пиксель -среднее его соседей
        int radius = 2;
        float sumR = 0, sumG = 0, sumB = 0;
        int count = 0;

        for (int dy = -radius; dy <= radius; dy++) 
        {
            for (int dx = -radius; dx <= radius; dx++) 
            {
                int nx = x + dx;
                int ny = y + dy;

                if (nx >= 0 && nx < width && ny >= 0 && ny < height) 
                {
                    Pixel p = pixels[ny * width + nx];
                    sumB += p.b;
                    sumG += p.g;
                    sumR += p.r;
                    count++;
                }
            }
        }

        if (count > 0) 
        {
            result[y * width + x] = 
            {
                (uint8_t)(sumB / count),
                (uint8_t)(sumG / count),
                (uint8_t)(sumR / count)
            };
        }
    }

    void applyBlur(int threads, int cores, int option, int iterations) 
    {
        DWORD_PTR mask = 0;
        for (int i = 0; i < cores; i++) 
        {
            mask |= (1 << i);
        }
        SetProcessAffinityMask(GetCurrentProcess(), mask);

        for (int iter = 0; iter < iterations; iter++) 
        {
            std::vector<Pixel> blurred = pixels;
            std::vector<std::thread> workers;

            if (option == 1) { // Горизонтальные полосы
                int rowsPerThread = height / threads;

                for (int t = 0; t < threads; t++) 
                {
                    int startRow = t * rowsPerThread;
                    int endRow = (t == threads - 1) ? height : startRow + rowsPerThread;

                    workers.emplace_back([this, startRow, endRow, &blurred]() 
                        {
                        for (int y = startRow; y < endRow; y++) 
                        {
                            for (int x = 0; x < width; x++) 
                            {
                                this->blurPixel(x, y, blurred);
                            }
                        }
                        });
                }
            }
            else if (option == 2) { // Вертикальные полосы
                int colsPerThread = width / threads;

                for (int t = 0; t < threads; t++) 
                {
                    int startCol = t * colsPerThread;
                    int endCol = (t == threads - 1) ? width : startCol + colsPerThread;

                    workers.emplace_back([this, startCol, endCol, &blurred]() 
                        {
                        for (int y = 0; y < height; y++) 
                        {
                            for (int x = startCol; x < endCol; x++) 
                            {
                                this->blurPixel(x, y, blurred);
                            }
                        }
                        });
                }
            }
            else { // Вариант 3 - простые блоки
                int blockSize = (width * height) / threads;

                for (int t = 0; t < threads; t++) 
                {
                    int startIdx = t * blockSize;
                    int endIdx = (t == threads - 1) ? width * height : startIdx + blockSize;

                    workers.emplace_back([this, startIdx, endIdx, &blurred]() 
                        {
                        for (int i = startIdx; i < endIdx; i++) 
                        {
                            int x = i % width;
                            int y = i / width;
                            this->blurPixel(x, y, blurred);
                        }
                        });
                }
            }

            // Ждем завершения всех потоков
            for (auto& t : workers) 
            {
                t.join();
            }

            pixels = blurred;
        }
    }
};

int main(int argc, char* argv[]) 
{
    if (argc != 7) 
    {
        std::cout << "Использование: blur.exe input.bmp output.bmp threads cores iterations option" << std::endl;
        std::cout << "  option: 1-горизонтально, 2-вертикально, 3-блоками" << std::endl;
        return 1;
    }

    const char* input = argv[1];
    const char* output = argv[2];
    int threads = atoi(argv[3]);
    int cores = atoi(argv[4]);
    int iterations = atoi(argv[5]);
    int option = atoi(argv[6]);

    SimpleBMP image;

    auto start = std::chrono::high_resolution_clock::now();

    if (!image.load(input)) 
    {
        std::cout << "Ошибка загрузки файла!" << std::endl;
        return 1;
    }

    image.applyBlur(threads, cores, option, iterations);

    if (!image.save(output)) 
    {
        std::cout << "Ошибка сохранения файла!" << std::endl;
        return 1;
    }

    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);

    std::cout << "Время выполнения: " << duration.count() << " мс" << std::endl;

    return 0;
}