//  14-апта: Толық Блинн-Фонг моделі. Қозғалатын жарық көзі. Material параметрлері.
//
//  Сахна: 9 куб z = 0 ... -40 бойымен (зигзаг), жарық көзі (ақ куб) бастапқы кубтың төңірегінде жүреді.
//
//  БАСҚАРУ
//    W A S D, тінтуір, дөңгелек (зум), Space / L-Shift, L-Ctrl, R (камераны қайтару), Tab (тінтуір), Esc
//    B        — 1-тапсырма: Фонг <-> Блинн-Фонг
//    [ ]      — 2-тапсырма: shininess 2 ... 256
//    T        — 3-тапсырма: жарық көзін тоқтату/жалғастыру
//    1 2 3 4  — 4-тапсырма: әлсіреу жиыны (1: d=7, 2: d=20, 3: d=100, 4: Kc1 Kl0.09 Kq0.032)
//    N        — әлсіреуді қосу/өшіру
//    M        — 5-тапсырма: карта -> картасыз (vec3(1.0)) -> терістелген карта -> карта ...
//    F1 F2 F3 — Қ1: материал пресеттері (резеңке, пластик, хром)
//    C        — Қ2: түрлі-түсті жарық
//    P        — Қ4: прожектор
// =============================================================
#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

#ifndef ASSET_DIR
#define ASSET_DIR "assets"
#endif

int gWidth = 800, gHeight = 600;


// ---------- камера ----------
const glm::vec3 CAM_START(0.0f, 1.2f, 4.5f);
glm::vec3 camPos   = CAM_START;
glm::vec3 camFront = glm::vec3(0.0f, 0.0f, -1.0f);
glm::vec3 camUp    = glm::vec3(0.0f, 1.0f, 0.0f);
float yaw = -90.0f, pitch = 0.0f, lastX = 400.0f, lastY = 300.0f, fov = 45.0f;
bool  firstMouse = true, invertY = false, mouseOn = true;
const float sensitivity = 0.1f;
#define TITLE0 "Week 14 - Blinn-Phong"
void onResize(GLFWwindow*, int w, int h) {
    glViewport(0, 0, w, h);
    gWidth = w;
    gHeight = (h > 0) ? h : 1;
}

void updateFront() {
    glm::vec3 dir;
    dir.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
    dir.y = sin(glm::radians(pitch));
    dir.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
    camFront = glm::normalize(dir);
}

void mouse_callback(GLFWwindow*, double xpos, double ypos) {
    if (!mouseOn) return;
    if (firstMouse) { lastX = (float)xpos; lastY = (float)ypos; firstMouse = false; }
    float xoffset = (float)xpos - lastX;
    float yoffset = lastY - (float)ypos;
    if (invertY) yoffset = -yoffset;
    lastX = (float)xpos;
    lastY = (float)ypos;
    yaw   += xoffset * sensitivity;
    pitch += yoffset * sensitivity;
    if (pitch >  89.0f) pitch =  89.0f;
    if (pitch < -89.0f) pitch = -89.0f;
    if (yaw >= 360.0f) yaw -= 360.0f;
    if (yaw <= -360.0f) yaw += 360.0f;
    updateFront();
}

void scroll_callback(GLFWwindow*, double, double yoffset) {
    fov -= (float)yoffset;
    if (fov < 1.0f) fov = 1.0f;
    if (fov > 90.0f) fov = 90.0f;
}

bool pressedOnce(GLFWwindow* window, int key) {
    static bool prev[GLFW_KEY_LAST + 1] = {};
    bool now = glfwGetKey(window, key) == GLFW_PRESS;
    bool fired = now && !prev[key];
    prev[key] = now;
    return fired;
}

// ---------- 11-аптадағы loadTexture ----------
unsigned int loadTexture(const char* path) {
    unsigned int id;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    stbi_set_flip_vertically_on_load(true);
    int w, h, n;
    unsigned char* data = stbi_load(path, &w, &h, &n, 0);
    if (data) {
        GLenum fmt = (n == 4) ? GL_RGBA : GL_RGB;
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, fmt, w, h, 0, fmt, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
        std::cout << path << " " << w << "x" << h << " арна: " << n << std::endl;
    } else {
        std::cerr << "Сурет жүктелмеді: " << path << std::endl;
    }
    stbi_image_free(data);
    return id;
}

// ---------- шейдерлер ----------
// Төбелік шейдер: FragPos ДҮНИЕЛІК кеңіскте, Normal — normalMatrix арқылы
const char* vsMain = R"(
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec2 aTexCoord;
layout (location = 2) in vec3 aNormal;

out vec3 FragPos;
out vec3 Normal;
out vec2 vTexCoord;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform mat3 normalMatrix;

void main() {
    FragPos   = vec3(model * vec4(aPos, 1.0));
    Normal    = normalMatrix * aNormal;
    vTexCoord = aTexCoord;
    gl_Position = projection * view * vec4(FragPos, 1.0);
}
)";

// Фрагмент шейдері: Блинн-Фонг + material/light құрылымдары + жылтырлық картасы + әлсіреу + прожектор.
// struct-тар uniform-нан ЖОҒАРЫ жарияланған (GLSL жоғарыдан төмен оқиды).
const char* fsMain = R"(
#version 330 core
in vec3 FragPos;
in vec3 Normal;
in vec2 vTexCoord;
out vec4 FragColor;

struct Material {
    vec3  ambient;
    vec3  diffuse;
    vec3  specular;
    float shininess;
};
struct Light {
    vec3  position;
    vec3  direction;      // прожектор: жарық көзінен сахнаға қарай
    vec3  ambient;
    vec3  diffuse;
    vec3  specular;
    float Kc, Kl, Kq;
    float cutOff, outerCutOff;   // бұрыштың КОСИНУСТАРЫ
};

uniform Material material;
uniform Light    light;
uniform vec3  viewPos;           // render циклінде жаңарады
uniform sampler2D diffuseMap;    // 0-бірлік
uniform sampler2D specularMap;   // 1-бірлік
uniform bool useBlinn;           // B
uniform bool useAtt;             // N
uniform bool useSpot;            // P
uniform int  specMode;           // 0 = карта, 1 = карта өшірулі (vec3(1.0)), 2 = терістелген карта

void main() {
    vec3 norm     = normalize(Normal);
    vec3 lightDir = normalize(light.position - FragPos);
    vec3 viewDir  = normalize(viewPos - FragPos);
    vec3 tex      = texture(diffuseMap, vTexCoord).rgb;

    vec3 ambient = light.ambient * material.ambient * tex;

    float diff   = max(dot(norm, lightDir), 0.0);
    vec3 diffuse = light.diffuse * diff * material.diffuse * tex;

    float spec = 0.0;
    if (diff > 0.0) {                                   // бет жарыққа қарамаса, дақ жоқ
        if (useBlinn) {
            vec3 halfway = normalize(lightDir + viewDir);   // ҚОСУ, алу емес
            spec = pow(max(dot(norm, halfway), 0.0), material.shininess);
        } else {
            vec3 reflectDir = reflect(-lightDir, norm);
            spec = pow(max(dot(reflectDir, viewDir), 0.0), material.shininess);
        }
    }
    vec3 specMap;
    if (specMode == 0)      specMap = texture(specularMap, vTexCoord).rgb;
    else if (specMode == 1) specMap = vec3(1.0);
    else                    specMap = vec3(1.0) - texture(specularMap, vTexCoord).rgb;
    vec3 specular = light.specular * spec * material.specular * specMap;

    if (useSpot) {                                      // ambient-ке intensity КӨБЕЙТІЛМЕЙДІ
        float theta     = dot(lightDir, normalize(-light.direction));
        float epsilon   = light.cutOff - light.outerCutOff;
        float intensity = clamp((theta - light.outerCutOff) / epsilon, 0.0, 1.0);
        diffuse  *= intensity;
        specular *= intensity;
    }
    if (useAtt) {                                       // ҮШ құраушыға да
        float d   = length(light.position - FragPos);
        float att = 1.0 / (light.Kc + light.Kl * d + light.Kq * d * d);
        ambient  *= att;
        diffuse  *= att;
        specular *= att;
    }
    FragColor = vec4(ambient + diffuse + specular, 1.0);
}
)";

// Шам кубы: бөлек, өте қарапайым шейдер (әйтпесе шам да жарықтанып, сұр болады)
const char* vsLamp = R"(
#version 330 core
layout (location = 0) in vec3 aPos;
uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
void main() { gl_Position = projection * view * model * vec4(aPos, 1.0); }
)";
const char* fsLamp = R"(
#version 330 core
out vec4 FragColor;
uniform vec3 lampColor;
void main() { FragColor = vec4(lampColor, 1.0); }
)";

unsigned int makeShader(const char* vsSrc, const char* fsSrc) {
    auto compile = [](GLenum type, const char* src) {
        unsigned int id = glCreateShader(type);
        glShaderSource(id, 1, &src, nullptr);
        glCompileShader(id);
        int ok;
        glGetShaderiv(id, GL_COMPILE_STATUS, &ok);
        if (!ok) { char log[512]; glGetShaderInfoLog(id, 512, nullptr, log); std::cerr << log << "\n"; }
        return id;
    };
    unsigned int vs = compile(GL_VERTEX_SHADER, vsSrc), fs = compile(GL_FRAGMENT_SHADER, fsSrc);
    unsigned int prog = glCreateProgram();
    glAttachShader(prog, vs);
    glAttachShader(prog, fs);
    glLinkProgram(prog);
    glDeleteShader(vs);
    glDeleteShader(fs);
    return prog;
}

// ---------- 1-қадам: vertices[] = позиция(3) + UV(2) + нормаль(3), 36 вершина ----------
// Нормаль — бет қарайтын БІРЛІК вектор: (0,0,1) алдыңғы, (0,0,-1) артқы, (1,0,0) оң, (-1,0,0) сол, (0,1,0) жоғарғы, (0,-1,0) төменгі.
// Бір жақтың алты төбесінде де нормаль бірдей (flat shading).
std::vector<float> buildVertices() {
    struct Face { glm::vec3 n, u, v; };
    const Face faces[6] = {
        {{ 1, 0, 0}, {0, 0,-1}, {0, 1, 0}}, {{-1, 0, 0}, {0, 0, 1}, {0, 1, 0}},
        {{ 0, 1, 0}, {1, 0, 0}, {0, 0,-1}}, {{ 0,-1, 0}, {1, 0, 0}, {0, 0, 1}},
        {{ 0, 0, 1}, {1, 0, 0}, {0, 1, 0}}, {{ 0, 0,-1}, {-1,0, 0}, {0, 1, 0}},
    };
    const float cu[4] = { -0.5f, 0.5f, 0.5f, -0.5f }, cv[4] = { -0.5f, -0.5f, 0.5f, 0.5f };
    const float uvu[4] = { 0, 1, 1, 0 }, uvv[4] = { 0, 0, 1, 1 };
    const int order[6] = { 0, 1, 2, 0, 2, 3 };
    std::vector<float> out;
    for (const Face& f : faces)
        for (int k : order) {
            glm::vec3 p = f.n * 0.5f + f.u * cu[k] + f.v * cv[k];
            out.insert(out.end(), { p.x, p.y, p.z, uvu[k], uvv[k], f.n.x, f.n.y, f.n.z });
        }
    return out;                                      // 36 x 8 = 288 сан
}

int main() {
    if (!glfwInit()) { std::cerr << "GLFW iske qosylmady\n"; return -1; }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_DEPTH_BITS, 24);
    GLFWwindow* window = glfwCreateWindow(gWidth, gHeight, TITLE0, nullptr, nullptr);
    if (!window) { std::cerr << "Tereze zhasalmady\n"; glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, onResize);
    glfwSwapInterval(1);
    if (gladLoadGL(glfwGetProcAddress) == 0) { std::cerr << "GLAD zhuktelmedi\n"; return -1; }
    std::cout << "GPU: " << glGetString(GL_RENDERER) << std::endl;

    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);
    updateFront();

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);

    // ---------- ЖАЛҒЫЗ VAO (барлық куб үшін) ----------
    std::vector<float> verts = buildVertices();
    unsigned int VAO, VBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(float), verts.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(5 * sizeof(float)));
    glEnableVertexAttribArray(2);
    glBindVertexArray(0);

    unsigned int shader   = makeShader(vsMain, fsMain);
    unsigned int lampProg = makeShader(vsLamp, fsLamp);

    // 4-қадам: екі текстура — 0 және 1 бірлікке
    unsigned int diffuseTex  = loadTexture((std::string(ASSET_DIR) + "/container.png").c_str());
    unsigned int specularTex = loadTexture((std::string(ASSET_DIR) + "/container_specular.png").c_str());
    glUseProgram(shader);
    glUniform1i(glGetUniformLocation(shader, "diffuseMap"), 0);    // бірлік НӨМІРІ, ID емес
    glUniform1i(glGetUniformLocation(shader, "specularMap"), 1);

    const int N = 9;
    glm::vec3 cubePos[N];
    for (int i = 0; i < N; i++)
        cubePos[i] = glm::vec3(i == 0 ? 0.0f : ((i % 2) ? 1.6f : -1.6f), 0.0f, -5.0f * i);   // z = 0 ... -40

    // 4-тапсырма: үш жиын (+ негізгі)
    struct AttSet { float Kc, Kl, Kq; const char* name; };
    const AttSet attSets[4] = {
        { 1.0f, 0.7f, 1.8f,       "d=7"   },
        { 1.0f, 0.22f, 0.20f,     "d=20"  },
        { 1.0f, 0.045f, 0.0075f,  "d=100" },
        { 1.0f, 0.09f, 0.032f,    "basic" },
    };
    int attIdx = 3;

    // Қ1: материал пресеттері
    struct Preset { glm::vec3 spec; float shin; const char* name; };
    const Preset presets[3] = {
        { glm::vec3(0.1f), 4.0f,   "rubber" },
        { glm::vec3(0.6f), 32.0f,  "plastic" },
        { glm::vec3(1.0f), 128.0f, "chrome" },
    };
    glm::vec3 matSpec(1.0f);
    float shininess = 32.0f;
    const char* matName = "default";

    bool useBlinn = true, useAtt = true, spot = false, colorful = false, lightFrozen = false;
    int specMode = 0;
    const char* specNames[3] = { "map", "OFF (vec3 1.0)", "INVERTED" };
    float lightTime = 0.0f;
    std::string lastTitle;
    float last = (float)glfwGetTime();

    while (!glfwWindowShouldClose(window)) {
        float now = (float)glfwGetTime(), dt = std::min(now - last, 0.05f);
        last = now;
        if (!lightFrozen) lightTime += dt;

        // ---------- енгізу ----------
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) glfwSetWindowShouldClose(window, true);
        float speed = 3.0f * dt;
        if (glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS) speed *= 2.0f;
        glm::vec3 right = glm::normalize(glm::cross(camFront, camUp));
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) camPos += speed * camFront;
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) camPos -= speed * camFront;
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) camPos -= right * speed;
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) camPos += right * speed;
        if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS) camPos += speed * camUp;
        if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) camPos -= speed * camUp;
        if (glm::length(camPos) > 40.0f) camPos = glm::normalize(camPos) * 40.0f;

        // 2-тапсырма: көбейту арқылы (2 мен 256 арасы кең)
        if (glfwGetKey(window, GLFW_KEY_RIGHT_BRACKET) == GLFW_PRESS) shininess = std::min(256.0f, shininess * (1.0f + 1.5f * dt));
        if (glfwGetKey(window, GLFW_KEY_LEFT_BRACKET) == GLFW_PRESS)  shininess = std::max(2.0f, shininess / (1.0f + 1.5f * dt));

        if (pressedOnce(window, GLFW_KEY_B)) useBlinn = !useBlinn;                 // 1-тапсырма
        if (pressedOnce(window, GLFW_KEY_T)) lightFrozen = !lightFrozen;
        if (pressedOnce(window, GLFW_KEY_1)) attIdx = 0;                           // 4-тапсырма
        if (pressedOnce(window, GLFW_KEY_2)) attIdx = 1;
        if (pressedOnce(window, GLFW_KEY_3)) attIdx = 2;
        if (pressedOnce(window, GLFW_KEY_4)) attIdx = 3;
        if (pressedOnce(window, GLFW_KEY_N)) useAtt = !useAtt;
        if (pressedOnce(window, GLFW_KEY_M)) specMode = (specMode + 1) % 3;        // 5-тапсырма
        if (pressedOnce(window, GLFW_KEY_C)) colorful = !colorful;
        if (pressedOnce(window, GLFW_KEY_P)) spot = !spot;
        const int fkeys[3] = { GLFW_KEY_F1, GLFW_KEY_F2, GLFW_KEY_F3 };
        for (int k = 0; k < 3; k++)
            if (pressedOnce(window, fkeys[k])) { matSpec = presets[k].spec; shininess = presets[k].shin; matName = presets[k].name; }
        if (pressedOnce(window, GLFW_KEY_R)) {
            camPos = CAM_START; yaw = -90.0f; pitch = 0.0f; fov = 45.0f; updateFront();
        }
        if (pressedOnce(window, GLFW_KEY_TAB)) {
            mouseOn = !mouseOn;
            glfwSetInputMode(window, GLFW_CURSOR, mouseOn ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
            if (mouseOn) firstMouse = true;
        }

        // ---------- 3-тапсырма: қозғалатын жарық ----------
        float t = lightTime;
        glm::vec3 lightPos(2.0f * std::sin(t * 0.7f), 1.0f + 0.5f * std::sin(t * 0.4f), 2.0f * std::cos(t * 0.7f));
        glm::vec3 lightDirection = glm::normalize(glm::vec3(0.0f, 0.0f, -8.0f) - lightPos);   // Қ4: әр кадр
        glm::vec3 lDiffuse(0.8f), lSpecular(1.0f);
        if (colorful) {                                                                       // Қ2
            lDiffuse  = glm::vec3(std::sin(t * 2.0f) * 0.5f + 0.5f, std::sin(t * 0.7f) * 0.5f + 0.5f, std::sin(t * 1.3f) * 0.5f + 0.5f);
            lSpecular = lDiffuse;
        }

        // ---------- сызу ----------
        glClearColor(0.05f, 0.06f, 0.10f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glm::mat4 view = glm::lookAt(camPos, camPos + camFront, camUp);
        glm::mat4 projection = glm::perspective(glm::radians(fov), (float)gWidth / (float)gHeight, 0.1f, 120.0f);

        glUseProgram(shader);
        auto U = [&](const char* n) { return glGetUniformLocation(shader, n); };
        glUniformMatrix4fv(U("projection"), 1, GL_FALSE, glm::value_ptr(projection));
        glUniformMatrix4fv(U("view"), 1, GL_FALSE, glm::value_ptr(view));
        glUniform3fv(U("viewPos"), 1, glm::value_ptr(camPos));                // 1-қадам: ЦИКЛДЕ
        glUniform3f(U("material.ambient"), 1.0f, 1.0f, 1.0f);
        glUniform3f(U("material.diffuse"), 1.0f, 1.0f, 1.0f);
        glUniform3fv(U("material.specular"), 1, glm::value_ptr(matSpec));
        glUniform1f(U("material.shininess"), shininess);
        glUniform3fv(U("light.position"), 1, glm::value_ptr(lightPos));
        glUniform3fv(U("light.direction"), 1, glm::value_ptr(lightDirection));
        glUniform3f(U("light.ambient"), 0.2f, 0.2f, 0.2f);
        glUniform3fv(U("light.diffuse"), 1, glm::value_ptr(lDiffuse));
        glUniform3fv(U("light.specular"), 1, glm::value_ptr(lSpecular));
        glUniform1f(U("light.Kc"), attSets[attIdx].Kc);
        glUniform1f(U("light.Kl"), attSets[attIdx].Kl);
        glUniform1f(U("light.Kq"), attSets[attIdx].Kq);
        glUniform1f(U("light.cutOff"), glm::cos(glm::radians(12.5f)));
        glUniform1f(U("light.outerCutOff"), glm::cos(glm::radians(17.5f)));
        glUniform1i(U("useBlinn"), useBlinn);
        glUniform1i(U("useAtt"), useAtt);
        glUniform1i(U("useSpot"), spot);
        glUniform1i(U("specMode"), specMode);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, diffuseTex);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, specularTex);
        glBindVertexArray(VAO);
        for (int i = 0; i < N; i++) {
            glm::mat4 model = glm::translate(glm::mat4(1.0f), cubePos[i]);
            model = glm::rotate(model, glm::radians(20.0f), glm::vec3(0.0f, 1.0f, 0.0f));   // көлбеу — бет бұрышы көрінсін
            glm::mat3 nm = glm::transpose(glm::inverse(glm::mat3(model)));
            glUniformMatrix4fv(U("model"), 1, GL_FALSE, glm::value_ptr(model));
            glUniformMatrix3fv(U("normalMatrix"), 1, GL_FALSE, glm::value_ptr(nm));
            glDrawArrays(GL_TRIANGLES, 0, 36);
        }

        glUseProgram(lampProg);                                               // шам: бөлек шейдер
        glUniformMatrix4fv(glGetUniformLocation(lampProg, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
        glUniformMatrix4fv(glGetUniformLocation(lampProg, "view"), 1, GL_FALSE, glm::value_ptr(view));
        glUniform3f(glGetUniformLocation(lampProg, "lampColor"), 1.0f, 1.0f, 1.0f);
        glm::mat4 lampModel = glm::translate(glm::mat4(1.0f), lightPos);
        lampModel = glm::scale(lampModel, glm::vec3(0.12f));
        glUniformMatrix4fv(glGetUniformLocation(lampProg, "model"), 1, GL_FALSE, glm::value_ptr(lampModel));
        glDrawArrays(GL_TRIANGLES, 0, 36);

        char buf[256];
        snprintf(buf, sizeof(buf), "%s | shininess %.1f | specmap: %s | atten: %s%s | %s | mat: %s%s%s",
                 useBlinn ? "BLINN-PHONG" : "PHONG", shininess, specNames[specMode], attSets[attIdx].name,
                 useAtt ? "" : " (OFF)", spot ? "SPOTLIGHT" : "POINT", matName, colorful ? " | color" : "",
                 lightFrozen ? " | frozen" : "");
        if (lastTitle != buf) { glfwSetWindowTitle(window, buf); lastTitle = buf; }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }
    glfwTerminate();
    return 0;
}