#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <iostream>
#include <string>
#include <cmath>
#include <vector>
#include <random>
#include <map>
#include <algorithm>
#include "Util.h"

struct Vec2 {
    float x, y;
    Vec2(float x = 0.0f, float y = 0.0f) : x(x), y(y) {}
};

struct BusStop {
    Vec2 position;      // screen position
    int number;         // bus-stop number (0-9)
    float radius = 0.05f; // радиус круга остановки
};

Vec2 busPosition;
Vec2 cursorPosition(0.0f, 0.0f); // Позиция курсора в OpenGL координатах

// Screen dimensions
int screenWidth = 800;
int screenHeight = 800;
float aspectRatio = 1.0f;

// Simulation state
enum BusState { MOVING, STOPPED, DOORS_OPEN };
BusState busState = MOVING;

// Stops and route
std::vector<BusStop> stops(10);
std::vector<Vec2> routePoints;
int currentStop = 0;
int nextStop = 1;
float busProgress = 0.0f;
float busSpeed = 0.2f;

// Timers
float stopTimer = 0.0f;
float doorsOpenTime = 10.0f;

// Passengers and fines
int passengerCount = 0;
int totalFines = 0;
bool inspectorPresent = false;
int inspectorBoardedAtStop = -1;

// Textures
unsigned int busTexture;
unsigned int doorOpenTexture;
unsigned int doorClosedTexture;
unsigned int inspectorTexture;
unsigned int mynameTexture;
unsigned int cursorTexture; // Текстура курсора

// Shaders
unsigned int colorShader;
unsigned int textureShader;

// VAOs
unsigned int VAO_rect;
unsigned int VAO_circle;
unsigned int VAO_line;  // Для линий маршрута
unsigned int VBO_line;  // VBO для линий

// Матрица проекции
float projection[16] = {
    1.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 1.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 1.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 1.0f
};

int endProgram(std::string message) {
    std::cout << message << std::endl;
    glfwTerminate();
    return -1;
}

// Улучшенные точечные шрифты 7x11 для цифр 0-9 (более детализированные)
const int digitPatterns[10][11][7] = {
    // 0
    {
        {0,1,1,1,1,1,0},
        {1,1,0,0,0,1,1},
        {1,1,0,0,0,1,1},
        {1,1,0,0,1,1,1},
        {1,1,0,1,1,1,1},
        {1,1,1,1,0,1,1},
        {1,1,1,0,0,1,1},
        {1,1,0,0,0,1,1},
        {1,1,0,0,0,1,1},
        {1,1,0,0,0,1,1},
        {0,1,1,1,1,1,0}
    },
    // 1
    {
        {0,0,0,1,1,0,0},
        {0,0,1,1,1,0,0},
        {0,1,1,1,1,0,0},
        {1,1,0,1,1,0,0},
        {0,0,0,1,1,0,0},
        {0,0,0,1,1,0,0},
        {0,0,0,1,1,0,0},
        {0,0,0,1,1,0,0},
        {0,0,0,1,1,0,0},
        {0,0,0,1,1,0,0},
        {1,1,1,1,1,1,1}
    },
    // 2
    {
        {0,1,1,1,1,1,0},
        {1,1,0,0,0,1,1},
        {1,1,0,0,0,1,1},
        {0,0,0,0,0,1,1},
        {0,0,0,0,1,1,0},
        {0,0,0,1,1,0,0},
        {0,0,1,1,0,0,0},
        {0,1,1,0,0,0,0},
        {1,1,0,0,0,0,0},
        {1,1,0,0,0,1,1},
        {1,1,1,1,1,1,1}
    },
    // 3
    {
        {0,1,1,1,1,1,0},
        {1,1,0,0,0,1,1},
        {0,0,0,0,0,1,1},
        {0,0,0,0,0,1,1},
        {0,0,0,1,1,1,0},
        {0,0,0,0,0,1,1},
        {0,0,0,0,0,1,1},
        {0,0,0,0,0,1,1},
        {0,0,0,0,0,1,1},
        {1,1,0,0,0,1,1},
        {0,1,1,1,1,1,0}
    },
    // 4
    {
        {0,0,0,0,1,1,0},
        {0,0,0,1,1,1,0},
        {0,0,1,1,1,1,0},
        {0,1,1,0,1,1,0},
        {1,1,0,0,1,1,0},
        {1,1,0,0,1,1,0},
        {1,1,1,1,1,1,1},
        {0,0,0,0,1,1,0},
        {0,0,0,0,1,1,0},
        {0,0,0,0,1,1,0},
        {0,0,0,0,1,1,0}
    },
    // 5
    {
        {1,1,1,1,1,1,1},
        {1,1,0,0,0,0,0},
        {1,1,0,0,0,0,0},
        {1,1,1,1,1,1,0},
        {0,0,0,0,0,1,1},
        {0,0,0,0,0,1,1},
        {0,0,0,0,0,1,1},
        {0,0,0,0,0,1,1},
        {0,0,0,0,0,1,1},
        {1,1,0,0,0,1,1},
        {0,1,1,1,1,1,0}
    },
    // 6
    {
        {0,1,1,1,1,1,0},
        {1,1,0,0,0,1,1},
        {1,1,0,0,0,0,0},
        {1,1,0,0,0,0,0},
        {1,1,1,1,1,1,0},
        {1,1,0,0,0,1,1},
        {1,1,0,0,0,1,1},
        {1,1,0,0,0,1,1},
        {1,1,0,0,0,1,1},
        {1,1,0,0,0,1,1},
        {0,1,1,1,1,1,0}
    },
    // 7
    {
        {1,1,1,1,1,1,1},
        {1,1,0,0,0,1,1},
        {0,0,0,0,0,1,1},
        {0,0,0,0,1,1,0},
        {0,0,0,0,1,1,0},
        {0,0,0,1,1,0,0},
        {0,0,0,1,1,0,0},
        {0,0,1,1,0,0,0},
        {0,0,1,1,0,0,0},
        {0,1,1,0,0,0,0},
        {0,1,1,0,0,0,0}
    },
    // 8
    {
        {0,1,1,1,1,1,0},
        {1,1,0,0,0,1,1},
        {1,1,0,0,0,1,1},
        {1,1,0,0,0,1,1},
        {0,1,1,1,1,1,0},
        {1,1,0,0,0,1,1},
        {1,1,0,0,0,1,1},
        {1,1,0,0,0,1,1},
        {1,1,0,0,0,1,1},
        {1,1,0,0,0,1,1},
        {0,1,1,1,1,1,0}
    },
    // 9
    {
        {0,1,1,1,1,1,0},
        {1,1,0,0,0,1,1},
        {1,1,0,0,0,1,1},
        {1,1,0,0,0,1,1},
        {1,1,0,0,0,1,1},
        {0,1,1,1,1,1,1},
        {0,0,0,0,0,1,1},
        {0,0,0,0,0,1,1},
        {0,0,0,0,0,1,1},
        {1,1,0,0,0,1,1},
        {0,1,1,1,1,1,0}
    }
};

// Обновление матрицы проекции
void updateProjection() {
    aspectRatio = (float)screenWidth / (float)screenHeight;

    if (aspectRatio > 1.0f) {
        // Ширина больше высоты
        projection[0] = 1.0f / aspectRatio;
        projection[5] = 1.0f;
    }
    else {
        // Высота больше ширины
        projection[0] = 1.0f;
        projection[5] = aspectRatio;
    }
}

// Обновление позиции курсора из координат мыши
void updateCursorPosition(double mouseX, double mouseY) {
    // Преобразуем координаты мыши в OpenGL координаты
    // mouseX: [0, screenWidth] -> [-aspectRatio, aspectRatio]
    // mouseY: [0, screenHeight] -> [-1, 1] (но Y инвертирован)

    cursorPosition.x = (mouseX / screenWidth) * 2.0f * aspectRatio - aspectRatio;
    cursorPosition.y = 1.0f - (mouseY / screenHeight) * 2.0f; // Инвертируем Y

    // Корректируем для квадратного отображения
    if (aspectRatio > 1.0f) {
        cursorPosition.x /= aspectRatio;
    }
    else {
        cursorPosition.y *= aspectRatio;
    }
}

// Рисует одну цифру по точечному шаблону 7x11
void drawDigit(int digit, float x, float y, float pixelSize, float r, float g, float b) {
    if (digit < 0 || digit > 9) return;

    float pixelWidth = pixelSize * 0.7f; // Пиксели чуть шире, чем высокие

    for (int row = 0; row < 11; row++) {
        for (int col = 0; col < 7; col++) {
            if (digitPatterns[digit][row][col] == 1) {
                float pixelX = x + col * pixelWidth;
                float pixelY = y - row * pixelSize;

                glUseProgram(colorShader);
                glUniform3f(glGetUniformLocation(colorShader, "objectColor"), r, g, b);
                glUniformMatrix4fv(glGetUniformLocation(colorShader, "projection"), 1, GL_FALSE, projection);

                float model[16] = {
                    pixelWidth, 0.0f, 0.0f, 0.0f,
                    0.0f, pixelSize, 0.0f, 0.0f,
                    0.0f, 0.0f, 1.0f, 0.0f,
                    pixelX, pixelY, 0.0f, 1.0f
                };

                glUniformMatrix4fv(glGetUniformLocation(colorShader, "model"), 1, GL_FALSE, model);
                glBindVertexArray(VAO_rect);
                glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
            }
        }
    }
}

// Рисует число из нескольких цифр с центрированием
void drawNumberCentered(int number, float centerX, float centerY, float pixelSize, float r, float g, float b) {
    std::string numStr = std::to_string(number);
    float pixelWidth = pixelSize * 0.7f;
    float spacing = pixelSize * 0.2f;

    // Рассчитываем общую ширину с учетом aspect ratio
    float totalWidth = numStr.length() * pixelWidth * 7 + (numStr.length() - 1) * spacing;
    float startX = centerX - totalWidth / 2.0f;

    for (size_t i = 0; i < numStr.length(); i++) {
        int digit = numStr[i] - '0';
        if (digit >= 0 && digit <= 9) {
            // Для каждой цифры рисуем 7 столбцов пикселей
            float digitStartX = startX + i * (pixelWidth * 7 + spacing);
            drawDigit(digit, digitStartX, centerY + pixelSize * 5.5f, pixelSize, r, g, b);
        }
    }
}

// Рисует одну цифру (для номеров остановок) с центрированием
void drawSingleDigitCentered(int digit, float centerX, float centerY, float pixelSize, float r, float g, float b) {
    if (digit < 0 || digit > 9) return;

    float pixelWidth = pixelSize * 0.7f;
    // Центрируем цифру 7x11
    float startX = centerX - (pixelWidth * 7) / 2.0f;
    float startY = centerY + pixelSize * 5.5f; // Смещаем вверх, так как координаты идут сверху вниз

    drawDigit(digit, startX, startY, pixelSize, r, g, b);
}

void initRouteLines() {
    // Создаем массив вершин для линий между остановками
    std::vector<float> vertices;

    for (int i = 0; i < 10; i++) {
        int j = (i + 1) % 10;
        // Добавляем две точки для каждой линии
        vertices.push_back(stops[i].position.x);
        vertices.push_back(stops[i].position.y);
        vertices.push_back(0.0f);

        vertices.push_back(stops[j].position.x);
        vertices.push_back(stops[j].position.y);
        vertices.push_back(0.0f);
    }

    // Создаем VAO и VBO для линий
    glGenVertexArrays(1, &VAO_line);
    glGenBuffers(1, &VBO_line);

    glBindVertexArray(VAO_line);
    glBindBuffer(GL_ARRAY_BUFFER, VBO_line);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);

    // Устанавливаем атрибуты вершин
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glBindVertexArray(0);
}

// Функция для рисования линий маршрута
void drawRouteLines() {
    glUseProgram(colorShader);
    glUniform3f(glGetUniformLocation(colorShader, "objectColor"), 1.0f, 0.0f, 0.0f);
    glUniformMatrix4fv(glGetUniformLocation(colorShader, "projection"), 1, GL_FALSE, projection);

    // Устанавливаем единичную матрицу для линий
    float model[16] = {
        1.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 1.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 1.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 1.0f
    };

    glUniformMatrix4fv(glGetUniformLocation(colorShader, "model"), 1, GL_FALSE, model);

    glLineWidth(3.0f);
    glBindVertexArray(VAO_line);
    glDrawArrays(GL_LINES, 0, 20); // 10 линий = 20 вершин
    glBindVertexArray(0);
}

void preprocessTexture(unsigned& texture, const char* filepath) {
    texture = loadImageToTexture(filepath);
    glBindTexture(GL_TEXTURE_2D, texture);
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glBindTexture(GL_TEXTURE_2D, 0);
}

void initStops() {
    float centerX = 0.0f;
    float centerY = 0.0f;
    float radius = 0.7f;

    for (int i = 0; i < 10; i++) {
        float angle = (i / 10.0f) * 2.0f * 3.14159f;
        stops[i].position.x = centerX + radius * cos(angle);
        stops[i].position.y = centerY + radius * sin(angle);
        stops[i].number = i;
    }
}

void initRectVAO() {
    float vertices[] = {
         0.5f,  0.5f, 0.0f, 1.0f, 1.0f,
         0.5f, -0.5f, 0.0f, 1.0f, 0.0f,
        -0.5f, -0.5f, 0.0f, 0.0f, 0.0f,
        -0.5f,  0.5f, 0.0f, 0.0f, 1.0f
    };

    unsigned int indices[] = { 0, 1, 3, 1, 2, 3 };
    unsigned int VBO, EBO;

    glGenVertexArrays(1, &VAO_rect);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO_rect);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);
}

void initCircleVAO(int segments = 36) {
    std::vector<float> vertices;
    vertices.push_back(0.0f); vertices.push_back(0.0f); vertices.push_back(0.0f);
    vertices.push_back(0.5f); vertices.push_back(0.5f);

    for (int i = 0; i <= segments; i++) {
        float angle = (i / (float)segments) * 2.0f * 3.14159f;
        vertices.push_back(cos(angle));
        vertices.push_back(sin(angle));
        vertices.push_back(0.0f);
        vertices.push_back(0.5f + 0.5f * cos(angle));
        vertices.push_back(0.5f + 0.5f * sin(angle));
    }

    unsigned int VBO;
    glGenVertexArrays(1, &VAO_circle);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO_circle);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);
}

void drawCircle(float x, float y, float radius, float r, float g, float b) {
    glUseProgram(colorShader);
    glUniform3f(glGetUniformLocation(colorShader, "objectColor"), r, g, b);
    glUniformMatrix4fv(glGetUniformLocation(colorShader, "projection"), 1, GL_FALSE, projection);

    float model[16] = {
        radius, 0.0f, 0.0f, 0.0f,
        0.0f, radius, 0.0f, 0.0f,
        0.0f, 0.0f, 1.0f, 0.0f,
        x, y, 0.0f, 1.0f
    };

    glUniformMatrix4fv(glGetUniformLocation(colorShader, "model"), 1, GL_FALSE, model);
    glBindVertexArray(VAO_circle);
    glDrawArrays(GL_TRIANGLE_FAN, 0, 38);
}

void drawRect(float x, float y, float width, float height, float r, float g, float b) {
    glUseProgram(colorShader);
    glUniform3f(glGetUniformLocation(colorShader, "objectColor"), r, g, b);
    glUniformMatrix4fv(glGetUniformLocation(colorShader, "projection"), 1, GL_FALSE, projection);

    float model[16] = {
        width, 0.0f, 0.0f, 0.0f,
        0.0f, height, 0.0f, 0.0f,
        0.0f, 0.0f, 1.0f, 0.0f,
        x, y, 0.0f, 1.0f
    };

    glUniformMatrix4fv(glGetUniformLocation(colorShader, "model"), 1, GL_FALSE, model);
    glBindVertexArray(VAO_rect);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
}

void drawTextureRect(float x, float y, float width, float height, unsigned int texture) {
    glUseProgram(textureShader);
    glUniformMatrix4fv(glGetUniformLocation(textureShader, "projection"), 1, GL_FALSE, projection);
    glBindTexture(GL_TEXTURE_2D, texture);

    float model[16] = {
        width, 0.0f, 0.0f, 0.0f,
        0.0f, height, 0.0f, 0.0f,
        0.0f, 0.0f, 1.0f, 0.0f,
        x, y, 0.0f, 1.0f
    };

    glUniformMatrix4fv(glGetUniformLocation(textureShader, "model"), 1, GL_FALSE, model);
    glBindVertexArray(VAO_rect);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
}

Vec2 lerp(Vec2 a, Vec2 b, float t) {
    return Vec2(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t);
}

void update(float deltaTime) {
    switch (busState) {
    case MOVING: {
        busProgress += busSpeed * deltaTime;
        if (busProgress >= 1.0f) {
            busProgress = 1.0f;
            busState = STOPPED;
            currentStop = nextStop;
            nextStop = (currentStop + 1) % 10;
            stopTimer = 0.0f;

            if (inspectorPresent && currentStop == inspectorBoardedAtStop) {
                inspectorPresent = false;
                passengerCount--;

                if (passengerCount > 0) {
                    std::random_device rd;
                    std::mt19937 gen(rd());
                    std::uniform_int_distribution<> dist(0, passengerCount - 1);
                    int finedPassengers = dist(gen);
                    totalFines += finedPassengers;
                    std::cout << "Fined " << finedPassengers << " passengers. Total fines: " << totalFines << std::endl;
                }
            }
        }
        busPosition = lerp(stops[currentStop].position, stops[nextStop].position, busProgress);
        break;
    }

    case STOPPED: {
        busPosition = stops[currentStop].position;
        stopTimer += deltaTime;
        if (stopTimer >= 2.0f)
            busState = DOORS_OPEN, stopTimer = 0.0f;
        break;
    }

    case DOORS_OPEN: {
        busPosition = stops[currentStop].position;
        stopTimer += deltaTime;
        if (stopTimer >= doorsOpenTime) {
            busState = MOVING;
            busProgress = 0.0f;
            stopTimer = 0.0f;
        }
        break;
    }
    }
}

void drawScene() {
    glClear(GL_COLOR_BUFFER_BIT);

    // 1. Рисуем маршрут (красные линии)
    drawRouteLines();

    // 2. Рисуем остановки с цифрами
    for (int i = 0; i < 10; i++) {
        drawCircle(stops[i].position.x, stops[i].position.y, stops[i].radius, 1.0f, 0.0f, 0.0f);
        // Цифры остановок - теперь более детализированные
        drawSingleDigitCentered(i, stops[i].position.x, stops[i].position.y, 0.003f, 1.0f, 1.0f, 1.0f);
    }

    // 3. Рисуем автобус
    drawTextureRect(busPosition.x, busPosition.y, 0.18f, 0.18f, busTexture);

    // 4. Иконка дверей - позиционируем в зависимости от aspect ratio
    float doorX = aspectRatio > 1.0f ? -aspectRatio + 0.2f : -0.9f;
    float doorY = 0.9f;
    if (busState == DOORS_OPEN) {
        drawTextureRect(doorX, doorY, 0.18f, 0.18f, doorOpenTexture);
    }
    else {
        drawTextureRect(doorX, doorY, 0.18f, 0.18f, doorClosedTexture);
    }

    // 5. Текстура имени над счетчиком пассажиров
    float nameX = aspectRatio > 1.0f ? aspectRatio - 0.3f : 0.75f;
    float nameY = 0.95f;
    drawTextureRect(nameX, nameY, 0.1f, 0.05f, mynameTexture);

    // 6. Счетчик пассажиров
    float passengerX = aspectRatio > 1.0f ? aspectRatio - 0.3f : 0.75f;
    float passengerY = 0.85f; // Смещено вниз
    drawRect(passengerX, passengerY, 0.1f, 0.06f, 0.5f, 0.5f, 0.5f);
    drawNumberCentered(passengerCount, passengerX, passengerY, 0.004f, 1.0f, 1.0f, 1.0f);

    // 7. Иконка контролера (оставляем на прежней высоте)
    if (inspectorPresent) {
        float inspectorX = aspectRatio > 1.0f ? aspectRatio - 0.2f : 0.8f;
        drawTextureRect(inspectorX, -0.9f, 0.1f, 0.1f, inspectorTexture);
    }

    // 8. Счетчик штрафов (смещен вниз)
    float fineX = aspectRatio > 1.0f ? aspectRatio - 0.3f : 0.75f;
    float fineY = 0.75f; // Смещено вниз
    drawRect(fineX, fineY, 0.1f, 0.06f, 0.5f, 0.5f, 0.5f);
    drawNumberCentered(totalFines, fineX, fineY, 0.004f, 1.0f, 1.0f, 1.0f);

    // 9. Текущая остановка (смещена вниз)
    float stopX = aspectRatio > 1.0f ? -aspectRatio + 0.2f : -0.9f;
    float stopY = 0.75f; // Смещено вниз
    drawRect(stopX, stopY, 0.1f, 0.06f, 0.7f, 0.7f, 0.9f);
    drawSingleDigitCentered(currentStop, stopX, stopY, 0.004f, 0.0f, 0.0f, 0.0f);

    // 10. Рисуем кастомный курсор (последним, чтобы был поверх всего)
    drawTextureRect(cursorPosition.x, cursorPosition.y, 0.08f, 0.08f, cursorTexture);
}

void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if (action == GLFW_PRESS) {
        if (key == GLFW_KEY_ESCAPE) {
            glfwSetWindowShouldClose(window, GLFW_TRUE);
            endProgram("Program closed by ESC key");
        }
        else if (key == GLFW_KEY_K) {
            if (busState == DOORS_OPEN && !inspectorPresent) {
                inspectorPresent = true;
                inspectorBoardedAtStop = (currentStop + 1) % 10;
                passengerCount++;
                std::cout << "Controller entered the bus at: " << currentStop << std::endl;
            }
        }
    }
}

void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods) {
    if (busState == DOORS_OPEN) {
        if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
            if (passengerCount < 50) {
                passengerCount++;
                std::cout << "Passenger boarded. Total: " << passengerCount << std::endl;
            }
        }
        else if (button == GLFW_MOUSE_BUTTON_RIGHT && action == GLFW_PRESS) {
            if (passengerCount > 0) {
                passengerCount--;
                std::cout << "Passenger exited. Total: " << passengerCount << std::endl;
            }
        }
    }
}

void cursorPositionCallback(GLFWwindow* window, double xpos, double ypos) {
    updateCursorPosition(xpos, ypos);
}

void framebufferSizeCallback(GLFWwindow* window, int width, int height) {
    screenWidth = width;
    screenHeight = height;
    glViewport(0, 0, width, height);
    updateProjection();
}

int main() {
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);

    GLFWwindow* window = glfwCreateWindow(screenWidth, screenHeight, "Bus route", NULL, NULL);
    if (window == NULL) return endProgram("Error creating window");

    glfwMakeContextCurrent(window);

    // Скрываем системный курсор
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_HIDDEN);

    glfwSetKeyCallback(window, keyCallback);
    glfwSetMouseButtonCallback(window, mouseButtonCallback);
    glfwSetCursorPosCallback(window, cursorPositionCallback);
    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);

    if (glewInit() != GLEW_OK) return endProgram("Error initializing GLEW!");

    colorShader = createShader("color.vert", "color.frag");
    textureShader = createShader("texture.vert", "texture.frag");

    if (colorShader == 0 || textureShader == 0) {
        return endProgram("Error creating shaders!");
    }

    initStops();
    busPosition = stops[0].position;

    preprocessTexture(busTexture, "res/bus.png");
    preprocessTexture(doorOpenTexture, "res/doorsOpened.png");
    preprocessTexture(doorClosedTexture, "res/doorsClosed.png");
    preprocessTexture(inspectorTexture, "res/inspector.png");
    preprocessTexture(mynameTexture, "res/myname.png");
    preprocessTexture(cursorTexture, "res/cursor.png"); // Загружаем текстуру курсора

    initRectVAO();
    initCircleVAO();
    initRouteLines();

    // Инициализируем проекцию
    updateProjection();

    glClearColor(0.3f, 0.3f, 0.3f, 1.0f);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    float lastTime = glfwGetTime();

    std::cout << "Simulation of bus route started!" << std::endl;
    std::cout << "Controls:" << std::endl;
    std::cout << "  LMB - passenger boards (when doors are open)" << std::endl;
    std::cout << "  RMB - passenger exits (when doors are open)" << std::endl;
    std::cout << "  K - controller enters (when doors are open)" << std::endl;
    std::cout << "  ESC - exit program" << std::endl;

    while (!glfwWindowShouldClose(window)) {
        float currentTime = glfwGetTime();
        float deltaTime = currentTime - lastTime;
        lastTime = currentTime;

        update(deltaTime);
        drawScene();

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteProgram(colorShader);
    glDeleteProgram(textureShader);
    glDeleteVertexArrays(1, &VAO_rect);
    glDeleteVertexArrays(1, &VAO_circle);
    glDeleteVertexArrays(1, &VAO_line);
    glDeleteBuffers(1, &VBO_line);

    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}