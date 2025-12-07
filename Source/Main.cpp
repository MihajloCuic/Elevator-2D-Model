#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <vector>
#include <cmath>
#include <string>

#include "../Header/Util.h"

// ==================== CONSTANTS ====================
const float TARGET_FPS = 75.0f;
const float TARGET_FRAME_TIME = 1.0f / TARGET_FPS;

const int NUM_FLOORS = 8;
const float FLOOR_HEIGHT = 0.2f;
const float FLOOR_START_Y = -0.8f;

const float ELEVATOR_WIDTH = 0.15f;
const float ELEVATOR_HEIGHT = 0.18f;
const float ELEVATOR_X = 0.8f;
const float ELEVATOR_SPEED = 0.3f;

const float PERSON_WIDTH = 0.05f;
const float PERSON_HEIGHT = 0.12f;
const float PERSON_SPEED = 0.5f;

const float DOOR_OPEN_TIME = 5.0f;
const float DOOR_SPEED = 0.5f;

// ==================== GLOBAL VARIABLES ====================
float elevatorY = FLOOR_START_Y + 2 * FLOOR_HEIGHT;
int elevatorCurrentFloor = 2;
int elevatorTargetFloor = -1;
bool elevatorMoving = false;
bool waitingForDoors = false;
std::vector<bool> floorRequests(NUM_FLOORS, false);
float doorOpenAmount = 0.0f;
bool doorOpen = false;
float doorTimer = 0.0f;
bool doorExtended = false;
bool elevatorStopped = false;
bool ventilationOn = false;
bool ventilationColorActive = false;
int firstTargetFloor = -1;

float personX = 0.55f;
float personY = FLOOR_START_Y + FLOOR_HEIGHT;
int personFloor = 1;
bool personInElevator = false;

double lastTime = 0.0;
double deltaTime = 0.0;

GLFWcursor* cursorNormal = nullptr;
GLFWcursor* cursorColored = nullptr;

unsigned int texCloseDoors = 0;
unsigned int texOpenDoors = 0;
unsigned int texStop = 0;
unsigned int texFan = 0;

// ==================== HELPER FUNCTIONS ====================
float getFloorY(int floor) {
    return FLOOR_START_Y + floor * FLOOR_HEIGHT;
}

bool isPointInRect(float px, float py, float rx, float ry, float rw, float rh) {
    return px >= rx && px <= rx + rw && py >= ry && py <= ry + rh;
}

int findNextFloor() {
    for (int i = 0; i < NUM_FLOORS; i++) {
        if (floorRequests[i]) {
            return i;
        }
    }
    return -1;
}

// ==================== CALLBACK FUNCTION ====================
void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
        glfwSetWindowShouldClose(window, true);
    }

    if (key == GLFW_KEY_C && action == GLFW_PRESS) {
        if (!personInElevator) {
            float personRightEdge = personX + PERSON_WIDTH / 2;
            float elevatorLeftEdge = ELEVATOR_X - ELEVATOR_WIDTH / 2;

            if (personRightEdge >= elevatorLeftEdge - 0.05f) {
                if (elevatorCurrentFloor != personFloor && !elevatorMoving && !waitingForDoors) {
                    elevatorTargetFloor = personFloor;
                    firstTargetFloor = personFloor;
                    elevatorMoving = true;

                    if (ventilationOn) {
                        ventilationColorActive = true;
                    }
                }
                else if (elevatorCurrentFloor == personFloor && !doorOpen && !elevatorMoving && !waitingForDoors) {
                    doorOpen = true;
                    doorTimer = DOOR_OPEN_TIME;
                    doorExtended = false;
                }
            }
        }
    }
}

void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods) {
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
        double xpos, ypos;
        glfwGetCursorPos(window, &xpos, &ypos);

        int width, height;
        glfwGetWindowSize(window, &width, &height);
        float x = (float)(xpos / width) * 2.0f - 1.0f;
        float y = -((float)(ypos / height) * 2.0f - 1.0f);

        float buttonStartX = -0.9f;
        float buttonStartY = 0.7f;
        float buttonWidth = 0.15f;
        float buttonHeight = 0.1f;
        float buttonSpacing = 0.05f;

        // ===== FLOOR BUTTONS =====
        for (int i = 0; i < NUM_FLOORS; i++) {
            int row = i / 4;
            int col = i % 4;
            float bx = buttonStartX + col * (buttonWidth + buttonSpacing);
            float by = buttonStartY - row * (buttonHeight + buttonSpacing);

            if (isPointInRect(x, y, bx, by - buttonHeight, buttonWidth, buttonHeight)) {
                if (personInElevator && !floorRequests[i] && i != elevatorCurrentFloor) {
                    floorRequests[i] = true;

                    if (!elevatorMoving && !waitingForDoors && elevatorTargetFloor == -1) {
                        elevatorTargetFloor = i;
                        firstTargetFloor = i;
                        elevatorMoving = true;

                        if (ventilationOn) {
                            ventilationColorActive = true;
                        }
                    }
                    else if (firstTargetFloor == -1) {
                        firstTargetFloor = i;
                    }
                }
            }
        }

        float controlY = buttonStartY - 2.5f * (buttonHeight + buttonSpacing);

        // ===== CLOSE DOORS BUTTON =====
        if (isPointInRect(x, y, buttonStartX, controlY - buttonHeight, buttonWidth, buttonHeight)) {
            if (personInElevator && doorOpen) {
                doorTimer = 0.0f;
            }
        }

        // ===== OPEN DOORS BUTTON =====
        if (isPointInRect(x, y, buttonStartX + buttonWidth + buttonSpacing, controlY - buttonHeight, buttonWidth, buttonHeight)) {
            if (personInElevator && doorOpen && !doorExtended) {
                doorTimer += DOOR_OPEN_TIME;
                doorExtended = true;
            }
        }

        // ===== STOP BUTTON =====
        if (isPointInRect(x, y, buttonStartX + 2 * (buttonWidth + buttonSpacing), controlY - buttonHeight, buttonWidth, buttonHeight)) {
            if (personInElevator) {
                elevatorStopped = !elevatorStopped;
            }
        }

        // ===== VANTILATION BUTTON =====
        if (isPointInRect(x, y, buttonStartX + 3 * (buttonWidth + buttonSpacing), controlY - buttonHeight, buttonWidth, buttonHeight)) {
            if (personInElevator) {
                ventilationOn = !ventilationOn;

                if (ventilationOn && elevatorMoving) {
                    ventilationColorActive = true;
                }
            }
        }
    }
}

void createRectangle(float* vertices, float x, float y, float width, float height, float r, float g, float b, float a) {
    vertices[0] = x; vertices[1] = y; vertices[2] = r; vertices[3] = g; vertices[4] = b; vertices[5] = a;
    vertices[6] = x + width; vertices[7] = y; vertices[8] = r; vertices[9] = g; vertices[10] = b; vertices[11] = a;
    vertices[12] = x + width; vertices[13] = y + height; vertices[14] = r; vertices[15] = g; vertices[16] = b; vertices[17] = a;
    vertices[18] = x; vertices[19] = y + height; vertices[20] = r; vertices[21] = g; vertices[22] = b; vertices[23] = a;
}

void createTexturedRectangle(float* vertices, float x, float y, float width, float height) {
    vertices[0] = x; vertices[1] = y; vertices[2] = 0.0f; vertices[3] = 0.0f;
    vertices[4] = x + width; vertices[5] = y; vertices[6] = 1.0f; vertices[7] = 0.0f;
    vertices[8] = x + width; vertices[9] = y + height; vertices[10] = 1.0f; vertices[11] = 1.0f;
    vertices[12] = x; vertices[13] = y + height; vertices[14] = 0.0f; vertices[15] = 1.0f;
}

void drawSegment(float* vertices, unsigned int VBO, float x, float y, float w, float h, float r, float g, float b) {
    createRectangle(vertices, x, y, w, h, r, g, b, 1.0f);
    glBufferSubData(GL_ARRAY_BUFFER, 0, 24 * sizeof(float), vertices);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
}

void drawDigit(float* vertices, unsigned int VBO, float cx, float cy, float size, int digit, float r, float g, float b) {
    float w = size * 0.6f;
    float h = size;
    float t = size * 0.12f;

    bool segments[10][7] = {
        {1,1,1,1,1,1,0},
        {0,1,1,0,0,0,0},
        {1,1,0,1,1,0,1},
        {1,1,1,1,0,0,1},
        {0,1,1,0,0,1,1},
        {1,0,1,1,0,1,1},
        {1,0,1,1,1,1,1},
        {1,1,1,0,0,0,0},
        {1,1,1,1,1,1,1},
        {1,1,1,1,0,1,1}
    };

    if (digit < 0 || digit > 9) return;

    float x = cx - w / 2;
    float y = cy - h / 2;

    if (segments[digit][0]) drawSegment(vertices, VBO, x + t, y + h - t, w - 2 * t, t, r, g, b);
    if (segments[digit][1]) drawSegment(vertices, VBO, x + w - t, y + h / 2, t, h / 2 - t, r, g, b);
    if (segments[digit][2]) drawSegment(vertices, VBO, x + w - t, y + t, t, h / 2 - t, r, g, b);
    if (segments[digit][3]) drawSegment(vertices, VBO, x + t, y, w - 2 * t, t, r, g, b);
    if (segments[digit][4]) drawSegment(vertices, VBO, x, y + t, t, h / 2 - t, r, g, b);
    if (segments[digit][5]) drawSegment(vertices, VBO, x, y + h / 2, t, h / 2 - t, r, g, b);
    if (segments[digit][6]) drawSegment(vertices, VBO, x + t, y + h / 2 - t / 2, w - 2 * t, t, r, g, b);
}

void drawLetterS(float* vertices, unsigned int VBO, float cx, float cy, float size, float r, float g, float b) {
    float w = size * 0.6f;
    float h = size;
    float t = size * 0.12f;
    float x = cx - w / 2;
    float y = cy - h / 2;

    drawSegment(vertices, VBO, x + t, y + h - t, w - 2 * t, t, r, g, b);
    drawSegment(vertices, VBO, x, y + h / 2, t, h / 2 - t, r, g, b);
    drawSegment(vertices, VBO, x + t, y + h / 2 - t / 2, w - 2 * t, t, r, g, b);
    drawSegment(vertices, VBO, x + w - t, y + t, t, h / 2 - t, r, g, b);
    drawSegment(vertices, VBO, x + t, y, w - 2 * t, t, r, g, b);
}

void drawLetterU(float* vertices, unsigned int VBO, float cx, float cy, float size, float r, float g, float b) {
    float w = size * 0.6f;
    float h = size;
    float t = size * 0.12f;
    float x = cx - w / 2;
    float y = cy - h / 2;

    drawSegment(vertices, VBO, x, y + t, t, h - t, r, g, b);
    drawSegment(vertices, VBO, x + w - t, y + t, t, h - t, r, g, b);
    drawSegment(vertices, VBO, x + t, y, w - 2 * t, t, r, g, b);
}

void drawLetterP(float* vertices, unsigned int VBO, float cx, float cy, float size, float r, float g, float b) {
    float w = size * 0.6f;
    float h = size;
    float t = size * 0.12f;
    float x = cx - w / 2;
    float y = cy - h / 2;

    drawSegment(vertices, VBO, x, y, t, h, r, g, b);
    drawSegment(vertices, VBO, x + t, y + h - t, w - 2 * t, t, r, g, b);
    drawSegment(vertices, VBO, x + w - t, y + h / 2, t, h / 2 - t, r, g, b);
    drawSegment(vertices, VBO, x + t, y + h / 2 - t / 2, w - 2 * t, t, r, g, b);
}

void drawLetterR(float* vertices, unsigned int VBO, float cx, float cy, float size, float r, float g, float b) {
    float w = size * 0.6f;
    float h = size;
    float t = size * 0.12f;
    float x = cx - w / 2;
    float y = cy - h / 2;

    drawSegment(vertices, VBO, x, y, t, h, r, g, b);
    drawSegment(vertices, VBO, x + t, y + h - t, w - 2 * t, t, r, g, b);
    drawSegment(vertices, VBO, x + w - t, y + h / 2, t, h / 2 - t, r, g, b);
    drawSegment(vertices, VBO, x + t, y + h / 2 - t / 2, w - 2 * t, t, r, g, b);
    drawSegment(vertices, VBO, x + w - t, y + t, t, h / 2 - t, r, g, b);
}

void drawFloorLabel(float* vertices, unsigned int VBO, float cx, float cy, float size, int floorIndex, float r, float g, float b) {
    if (floorIndex == 0) {
        drawLetterS(vertices, VBO, cx - size * 0.35f, cy, size, r, g, b);
        drawLetterU(vertices, VBO, cx + size * 0.35f, cy, size, r, g, b);
    }
    else if (floorIndex == 1) {
        drawLetterP(vertices, VBO, cx - size * 0.35f, cy, size, r, g, b);
        drawLetterR(vertices, VBO, cx + size * 0.35f, cy, size, r, g, b);
    }
    else {
        drawDigit(vertices, VBO, cx, cy, size, floorIndex - 1, r, g, b);
    }
}

void drawIconOnButton(unsigned int textureShader, unsigned int VAO_tex, unsigned int VBO_tex, unsigned int EBO,
    float* texVertices, unsigned int texture,
    float bx, float by, float bw, float bh, float padding) {
    if (texture == 0) return;

    unsigned int indices[] = { 0, 1, 2, 2, 3, 0 };

    glUseProgram(textureShader);
    glBindVertexArray(VAO_tex);
    glBindBuffer(GL_ARRAY_BUFFER, VBO_tex);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture);
    glUniform1i(glGetUniformLocation(textureShader, "uTex"), 0);

    float iconX = bx + padding;
    float iconY = by + padding;
    float iconW = bw - 2 * padding;
    float iconH = bh - 2 * padding;

    createTexturedRectangle(texVertices, iconX, iconY, iconW, iconH);
    glBufferSubData(GL_ARRAY_BUFFER, 0, 16 * sizeof(float), texVertices);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

    glBindTexture(GL_TEXTURE_2D, 0);
}

// ==================== MAIN ====================
int main() {
    if (!glfwInit()) {
        std::cout << "GLFW greska!" << std::endl;
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWmonitor* monitor = glfwGetPrimaryMonitor();
    const GLFWvidmode* mode = glfwGetVideoMode(monitor);

    glfwWindowHint(GLFW_DECORATED, GLFW_FALSE);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);

    GLFWwindow* window = glfwCreateWindow(mode->width, mode->height, "Lift - Mihajlo Cuic SV43/2022", NULL, NULL);

    if (window == NULL) {
        std::cout << "Prozor greska!" << std::endl;
        glfwTerminate();
        return -1;
    }

    glfwSetWindowPos(window, 0, 0);
    glfwMakeContextCurrent(window);

    if (glewInit() != GLEW_OK) {
        std::cout << "GLEW greska!" << std::endl;
        return -1;
    }

    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
    glfwSetKeyCallback(window, keyCallback);
    glfwSetMouseButtonCallback(window, mouseButtonCallback);

    cursorNormal = loadImageToCursor("Textures/cursor_propeler.png");
    if (cursorNormal == nullptr) {
        cursorNormal = loadImageToCursor("Textures/cursor_propeler.png");
    }

    cursorColored = loadImageToCursor("Textures/cursor_propeler_colored.png");
    if (cursorColored == nullptr) {
        cursorColored = loadImageToCursor("Textures/cursor_propeler_colored.png");
    }

    if (cursorNormal != nullptr) {
        glfwSetCursor(window, cursorNormal);
        std::cout << "Kursor USPESNO postavljen!" << std::endl;
    }

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    unsigned int colorShader = createShader("Shaders/color.vert", "Shaders/color.frag");
    unsigned int textureShader = createShader("Shaders/texture.vert", "Shaders/texture.frag");

    unsigned int VAO_rect, VBO_rect;
    glGenVertexArrays(1, &VAO_rect);
    glGenBuffers(1, &VBO_rect);

    glBindVertexArray(VAO_rect);
    glBindBuffer(GL_ARRAY_BUFFER, VBO_rect);
    glBufferData(GL_ARRAY_BUFFER, 24 * sizeof(float), NULL, GL_DYNAMIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);

    unsigned int VAO_tex, VBO_tex;
    glGenVertexArrays(1, &VAO_tex);
    glGenBuffers(1, &VBO_tex);

    glBindVertexArray(VAO_tex);
    glBindBuffer(GL_ARRAY_BUFFER, VBO_tex);
    glBufferData(GL_ARRAY_BUFFER, 16 * sizeof(float), NULL, GL_DYNAMIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);

    unsigned int indices[] = { 0, 1, 2, 2, 3, 0 };
    unsigned int EBO;
    glGenBuffers(1, &EBO);

    unsigned int texStudent = loadImageToTexture("Textures/student_info.png");
    if (texStudent == 0) {
        texStudent = loadImageToTexture("Textures/student_info.png");
    }

    if (texStudent != 0) {
        glBindTexture(GL_TEXTURE_2D, texStudent);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glBindTexture(GL_TEXTURE_2D, 0);
    }

    texCloseDoors = loadImageToTexture("Textures/icon_close_door.png");
    if (texCloseDoors == 0) texCloseDoors = loadImageToTexture("Textures/icon_close_door.png");

    texOpenDoors = loadImageToTexture("Textures/icon_open_door.png");
    if (texOpenDoors == 0) texOpenDoors = loadImageToTexture("Textures/icon_open_door.png");

    texStop = loadImageToTexture("Textures/icon_stop.png");
    if (texStop == 0) texStop = loadImageToTexture("Textures/icon_stop.png");

    texFan = loadImageToTexture("Textures/icon_fan.png");
    if (texFan == 0) texFan = loadImageToTexture("Textures/icon_fan.png");

    unsigned int iconTextures[] = { texCloseDoors, texOpenDoors, texStop, texFan };
    for (int i = 0; i < 4; i++) {
        if (iconTextures[i] != 0) {
            glBindTexture(GL_TEXTURE_2D, iconTextures[i]);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        }
    }
    glBindTexture(GL_TEXTURE_2D, 0);

    float vertices[24];
    float texVertices[16];

    lastTime = glfwGetTime();

    while (!glfwWindowShouldClose(window)) {
        double currentTime = glfwGetTime();
        deltaTime = currentTime - lastTime;

        if (deltaTime < TARGET_FRAME_TIME) {
            continue;
        }
        lastTime = currentTime;

        // ===== CURSOR UPDATE =====
        if (ventilationColorActive) {
            if (cursorColored) glfwSetCursor(window, cursorColored);
        }
        else {
            if (cursorNormal) glfwSetCursor(window, cursorNormal);
        }

        // ===== INPUT =====
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) {
            if (personInElevator) {
                float leftLimit = ELEVATOR_X - ELEVATOR_WIDTH / 2 + PERSON_WIDTH / 2;
                personX -= PERSON_SPEED * (float)deltaTime;
                if (personX < leftLimit) personX = leftLimit;

                if (doorOpen && personX <= leftLimit + 0.01f) {
                    personInElevator = false;
                    personFloor = elevatorCurrentFloor;
                    personY = getFloorY(personFloor);
                }
            }
            else {
                personX -= PERSON_SPEED * (float)deltaTime;
                if (personX < 0.1f) personX = 0.1f;
            }
        }

        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) {
            if (personInElevator) {
                float rightLimit = ELEVATOR_X + ELEVATOR_WIDTH / 2 - PERSON_WIDTH / 2;
                personX += PERSON_SPEED * (float)deltaTime;
                if (personX > rightLimit) personX = rightLimit;
            }
            else {
                float elevatorLeftEdge = ELEVATOR_X - ELEVATOR_WIDTH / 2;
                personX += PERSON_SPEED * (float)deltaTime;

                if (doorOpen && elevatorCurrentFloor == personFloor) {
                    if (personX + PERSON_WIDTH / 2 >= elevatorLeftEdge) {
                        personInElevator = true;
                        personX = ELEVATOR_X;
                    }
                }
                else {
                    if (personX + PERSON_WIDTH / 2 > elevatorLeftEdge) {
                        personX = elevatorLeftEdge - PERSON_WIDTH / 2;
                    }
                }
            }
        }

        // ===== ELEVATOR MOVEMENT =====
        if (elevatorMoving && !elevatorStopped && !waitingForDoors && elevatorTargetFloor != -1) {
            float targetY = getFloorY(elevatorTargetFloor);

            if (elevatorY < targetY) {
                elevatorY += ELEVATOR_SPEED * (float)deltaTime;
                if (elevatorY >= targetY) {
                    elevatorY = targetY;
                    elevatorCurrentFloor = elevatorTargetFloor;
                    floorRequests[elevatorCurrentFloor] = false;

                    if (elevatorCurrentFloor == firstTargetFloor) {
                        ventilationColorActive = false;
                        firstTargetFloor = -1;
                    }

                    doorOpen = true;
                    doorTimer = DOOR_OPEN_TIME;
                    doorExtended = false;
                    waitingForDoors = true;
                    elevatorTargetFloor = -1;
                }
            }
            else if (elevatorY > targetY) {
                elevatorY -= ELEVATOR_SPEED * (float)deltaTime;
                if (elevatorY <= targetY) {
                    elevatorY = targetY;
                    elevatorCurrentFloor = elevatorTargetFloor;
                    floorRequests[elevatorCurrentFloor] = false;

                    if (elevatorCurrentFloor == firstTargetFloor) {
                        ventilationColorActive = false;
                        firstTargetFloor = -1;
                    }

                    doorOpen = true;
                    doorTimer = DOOR_OPEN_TIME;
                    doorExtended = false;
                    waitingForDoors = true;
                    elevatorTargetFloor = -1;
                }
            }
        }

        // ===== DOORS =====
        if (doorOpen) {
            doorTimer -= (float)deltaTime;
            if (doorOpenAmount < 1.0f) {
                doorOpenAmount += DOOR_SPEED * (float)deltaTime;
                if (doorOpenAmount > 1.0f) doorOpenAmount = 1.0f;
            }
            if (doorTimer <= 0.0f) {
                doorOpen = false;
            }
        }
        else {
            if (doorOpenAmount > 0.0f) {
                doorOpenAmount -= DOOR_SPEED * (float)deltaTime;
                if (doorOpenAmount < 0.0f) doorOpenAmount = 0.0f;
            }

            if (doorOpenAmount <= 0.0f && waitingForDoors) {
                waitingForDoors = false;

                int nextFloor = findNextFloor();
                if (nextFloor != -1) {
                    elevatorTargetFloor = nextFloor;
                    elevatorMoving = true;

                    if (ventilationOn && firstTargetFloor == -1) {
                        firstTargetFloor = nextFloor;
                        ventilationColorActive = true;
                    }
                }
                else {
                    elevatorMoving = false;
                }
            }
        }

        if (personInElevator) {
            personY = elevatorY;
            personFloor = elevatorCurrentFloor;
        }

        // ==================== RENDERING ====================
        glClearColor(0.1f, 0.1f, 0.15f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        glUseProgram(colorShader);
        glBindVertexArray(VAO_rect);
        glBindBuffer(GL_ARRAY_BUFFER, VBO_rect);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

        createRectangle(vertices, 0.0f, -1.0f, 1.0f, 2.0f, 0.2f, 0.2f, 0.25f, 1.0f);
        glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

        for (int i = 0; i < NUM_FLOORS; i++) {
            float floorY = getFloorY(i);
            createRectangle(vertices, 0.05f, floorY - 0.02f, 0.7f, 0.02f, 0.4f, 0.3f, 0.2f, 1.0f);
            glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
            glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

            createRectangle(vertices, 0.07f, floorY + 0.02f, 0.12f, 0.08f, 0.15f, 0.15f, 0.2f, 1.0f);
            glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
            glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

            drawFloorLabel(vertices, VBO_rect, 0.13f, floorY + 0.06f, 0.05f, i, 1.0f, 1.0f, 1.0f);
        }

        createRectangle(vertices, ELEVATOR_X - ELEVATOR_WIDTH / 2 - 0.02f, -0.85f, 0.02f, 1.8f, 0.3f, 0.3f, 0.35f, 1.0f);
        glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

        createRectangle(vertices, ELEVATOR_X - ELEVATOR_WIDTH / 2, elevatorY, ELEVATOR_WIDTH, ELEVATOR_HEIGHT, 0.6f, 0.6f, 0.65f, 1.0f);
        glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

        bool shouldDrawPerson = !personInElevator || (personInElevator && doorOpenAmount > 0.1f);

        if (shouldDrawPerson) {
            float personDrawY = personInElevator ? elevatorY + 0.02f : personY + 0.02f;
            createRectangle(vertices, personX - PERSON_WIDTH / 2, personDrawY, PERSON_WIDTH, PERSON_HEIGHT * 0.6f, 0.2f, 0.4f, 0.8f, 1.0f);
            glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
            glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

            createRectangle(vertices, personX - PERSON_WIDTH / 3, personDrawY + PERSON_HEIGHT * 0.6f, PERSON_WIDTH * 0.66f, PERSON_HEIGHT * 0.4f, 0.9f, 0.75f, 0.6f, 1.0f);
            glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
            glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
        }

        float doorWidth = (ELEVATOR_WIDTH / 2) * (1.0f - doorOpenAmount);
        if (doorWidth > 0.001f) {
            createRectangle(vertices, ELEVATOR_X - ELEVATOR_WIDTH / 2, elevatorY, doorWidth, ELEVATOR_HEIGHT, 0.35f, 0.35f, 0.4f, 1.0f);
            glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
            glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

            createRectangle(vertices, ELEVATOR_X + ELEVATOR_WIDTH / 2 - doorWidth, elevatorY, doorWidth, ELEVATOR_HEIGHT, 0.35f, 0.35f, 0.4f, 1.0f);
            glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
            glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
        }

        float frameThickness = 0.01f;
        createRectangle(vertices, ELEVATOR_X - ELEVATOR_WIDTH / 2 - frameThickness, elevatorY, frameThickness, ELEVATOR_HEIGHT, 0.2f, 0.2f, 0.25f, 1.0f);
        glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

        createRectangle(vertices, ELEVATOR_X + ELEVATOR_WIDTH / 2, elevatorY, frameThickness, ELEVATOR_HEIGHT, 0.2f, 0.2f, 0.25f, 1.0f);
        glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

        createRectangle(vertices, ELEVATOR_X - ELEVATOR_WIDTH / 2 - frameThickness, elevatorY + ELEVATOR_HEIGHT, ELEVATOR_WIDTH + 2 * frameThickness, frameThickness, 0.2f, 0.2f, 0.25f, 1.0f);
        glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

        createRectangle(vertices, ELEVATOR_X - ELEVATOR_WIDTH / 2 - frameThickness, elevatorY - frameThickness, ELEVATOR_WIDTH + 2 * frameThickness, frameThickness, 0.2f, 0.2f, 0.25f, 1.0f);
        glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

        // ===== LEFT HALF - PANEL =====
        createRectangle(vertices, -1.0f, -1.0f, 1.0f, 2.0f, 0.15f, 0.15f, 0.2f, 1.0f);
        glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

        createRectangle(vertices, -0.95f, -0.8f, 0.9f, 1.7f, 0.25f, 0.25f, 0.3f, 1.0f);
        glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

        float buttonStartX = -0.9f;
        float buttonStartY = 0.7f;
        float buttonWidth = 0.15f;
        float buttonHeight = 0.1f;
        float buttonSpacing = 0.05f;

        for (int i = 0; i < NUM_FLOORS; i++) {
            int row = i / 4;
            int col = i % 4;
            float bx = buttonStartX + col * (buttonWidth + buttonSpacing);
            float by = buttonStartY - row * (buttonHeight + buttonSpacing);

            float r = 0.4f, g = 0.4f, b = 0.5f;
            if (floorRequests[i]) { r = 0.8f; g = 0.6f; b = 0.2f; }
            if (i == elevatorCurrentFloor && !elevatorMoving && !waitingForDoors) { r = 0.2f; g = 0.7f; b = 0.3f; }

            createRectangle(vertices, bx, by - buttonHeight, buttonWidth, buttonHeight, r, g, b, 1.0f);
            glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
            glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

            drawFloorLabel(vertices, VBO_rect, bx + buttonWidth / 2, by - buttonHeight / 2, 0.06f, i, 1.0f, 1.0f, 1.0f);

            if (floorRequests[i]) {
                float bw = 0.01f;
                createRectangle(vertices, bx, by, buttonWidth, bw, 1.0f, 1.0f, 1.0f, 1.0f);
                glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
                glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
                createRectangle(vertices, bx, by - buttonHeight, buttonWidth, bw, 1.0f, 1.0f, 1.0f, 1.0f);
                glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
                glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
                createRectangle(vertices, bx, by - buttonHeight, bw, buttonHeight, 1.0f, 1.0f, 1.0f, 1.0f);
                glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
                glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
                createRectangle(vertices, bx + buttonWidth - bw, by - buttonHeight, bw, buttonHeight, 1.0f, 1.0f, 1.0f, 1.0f);
                glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
                glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
            }
        }

        // ===== CONTROL BUTTONS =====
        float controlY = buttonStartY - 2.5f * (buttonHeight + buttonSpacing);
        float iconPadding = 0.02f;

        float btn1X = buttonStartX;
        float btn1Y = controlY - buttonHeight;
        createRectangle(vertices, btn1X, btn1Y, buttonWidth, buttonHeight, 0.7f, 0.2f, 0.2f, 1.0f);
        glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

        float btn2X = buttonStartX + buttonWidth + buttonSpacing;
        float btn2Y = controlY - buttonHeight;
        float openG = doorExtended ? 0.4f : 0.7f;
        createRectangle(vertices, btn2X, btn2Y, buttonWidth, buttonHeight, 0.2f, openG, 0.2f, 1.0f);
        glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

        float btn3X = buttonStartX + 2 * (buttonWidth + buttonSpacing);
        float btn3Y = controlY - buttonHeight;
        float stopR = elevatorStopped ? 1.0f : 0.8f;
        float stopG = elevatorStopped ? 0.0f : 0.6f;
        createRectangle(vertices, btn3X, btn3Y, buttonWidth, buttonHeight, stopR, stopG, 0.0f, 1.0f);
        glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

        float btn4X = buttonStartX + 3 * (buttonWidth + buttonSpacing);
        float btn4Y = controlY - buttonHeight;
        float ventR = ventilationOn ? 0.3f : 0.2f;
        float ventG = ventilationOn ? 0.7f : 0.3f;
        float ventB = ventilationOn ? 1.0f : 0.6f;
        createRectangle(vertices, btn4X, btn4Y, buttonWidth, buttonHeight, ventR, ventG, ventB, 1.0f);
        glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

        drawIconOnButton(textureShader, VAO_tex, VBO_tex, EBO, texVertices, texCloseDoors, btn1X, btn1Y, buttonWidth, buttonHeight, iconPadding);
        drawIconOnButton(textureShader, VAO_tex, VBO_tex, EBO, texVertices, texOpenDoors, btn2X, btn2Y, buttonWidth, buttonHeight, iconPadding);
        drawIconOnButton(textureShader, VAO_tex, VBO_tex, EBO, texVertices, texStop, btn3X, btn3Y, buttonWidth, buttonHeight, iconPadding);
        drawIconOnButton(textureShader, VAO_tex, VBO_tex, EBO, texVertices, texFan, btn4X, btn4Y, buttonWidth, buttonHeight, iconPadding);

        glUseProgram(colorShader);
        glBindVertexArray(VAO_rect);
        glBindBuffer(GL_ARRAY_BUFFER, VBO_rect);

        createRectangle(vertices, -0.55f, -0.5f, 0.5f, 0.25f, 0.1f, 0.1f, 0.15f, 1.0f);
        glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

        drawFloorLabel(vertices, VBO_rect, -0.3f, -0.375f, 0.15f, elevatorCurrentFloor, 1.0f, 0.3f, 0.3f);

        if (texStudent != 0) {
            glUseProgram(textureShader);
            glBindVertexArray(VAO_tex);
            glBindBuffer(GL_ARRAY_BUFFER, VBO_tex);
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
            glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, texStudent);
            glUniform1i(glGetUniformLocation(textureShader, "uTex"), 0);

            createTexturedRectangle(texVertices, 0.45f, -0.98f, 0.53f, 0.15f);
            glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(texVertices), texVertices);
            glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

            glBindTexture(GL_TEXTURE_2D, 0);
        }

        glBindVertexArray(0);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // Cleanup
    glDeleteVertexArrays(1, &VAO_rect);
    glDeleteBuffers(1, &VBO_rect);
    glDeleteVertexArrays(1, &VAO_tex);
    glDeleteBuffers(1, &VBO_tex);
    glDeleteBuffers(1, &EBO);
    glDeleteProgram(colorShader);
    glDeleteProgram(textureShader);

    if (texStudent != 0) glDeleteTextures(1, &texStudent);
    if (texCloseDoors != 0) glDeleteTextures(1, &texCloseDoors);
    if (texOpenDoors != 0) glDeleteTextures(1, &texOpenDoors);
    if (texStop != 0) glDeleteTextures(1, &texStop);
    if (texFan != 0) glDeleteTextures(1, &texFan);

    if (cursorNormal) glfwDestroyCursor(cursorNormal);
    if (cursorColored) glfwDestroyCursor(cursorColored);

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}