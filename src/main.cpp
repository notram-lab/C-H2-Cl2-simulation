#include <iostream>
#include "particle.h"
#include <vector>
#include <cstdlib>
#include <ctime>
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <algorithm>
#include <cmath>
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

//-------------------------------------------------------shaderek-------------------------------------------
const char* vertexShaderSource = R"(
    #version 330 core
    layout (location = 0) in vec3 aPos;
    uniform mat4 model;
    uniform mat4 view;
    uniform mat4 projection;
    uniform float alpha;
    out float fragAlpha;
    void main()
    {
        gl_Position = projection * view * model * vec4(aPos, 1.0);
        fragAlpha = alpha;
    }
)";

const char* fragmentShaderSource = R"(
    #version 330 core
    in float fragAlpha;
    out vec4 FragColor;
    uniform vec3 color;
    void main()
    {
        FragColor = vec4(color, fragAlpha);
    }
)";

//---------------------------------------------------generatesphere fv----------------------------------------------------------------
std::vector<float> generateSphere(float radius, int stacks, int slices)
{
    std::vector<float> vertices;

    for (int i = 0; i < stacks; i++)
    {
        float phi1 = M_PI * i / stacks;
        float phi2 = M_PI * (1+i) / stacks;

        for (int j = 0; j < slices; j++)
        {
            float theta1 = 2.0f * M_PI * j / slices;
            float theta2 = 2.0f * M_PI * (j+1) / slices;

            //4sarokpont
            glm::vec3 p1 = {radius * sin(phi1) * cos(theta1), radius * cos(phi1), radius * sin(phi1) * sin(theta1)};
            glm::vec3 p2 = {radius * sin(phi1) * cos(theta2), radius * cos(phi1), radius * sin(phi1) * sin(theta2)};
            glm::vec3 p3 = {radius * sin(phi2) * cos(theta1), radius * cos(phi2), radius * sin(phi2) * sin(theta1)};
            glm::vec3 p4 = {radius * sin(phi2) * cos(theta2), radius * cos(phi2), radius * sin(phi2) * sin(theta2)};

            // 1.háromszögek
            vertices.insert(vertices.end(), {p1.x, p1.y, p1.z,});
            vertices.insert(vertices.end(), {p2.x, p2.y, p2.z,});
            vertices.insert(vertices.end(), {p3.x, p3.y, p3.z,});

            //2.háromszögek
            vertices.insert(vertices.end(), {p2.x, p2.y, p2.z,});
            vertices.insert(vertices.end(), {p4.x, p4.y, p4.z,});
            vertices.insert(vertices.end(), {p3.x, p3.y, p3.z,});  
        }
        
    }
    return vertices;

}

void setupMesh(unsigned int& VAO, unsigned int& VBO, const std::vector<float>& vertices)
{
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3* sizeof(float),(void*)0);
    glEnableVertexAttribArray(0);
}

//kamera változók
glm::vec3 cameraPos   = glm::vec3(0.0f, 1.0f, 5.0f);
glm::vec3 cameraFront = glm::vec3(0.0f, 0.0f, -1.0f);
glm::vec3 cameraUp    = glm::vec3(0.0f, 1.0f, 0.0f);

float yaw        = -90.0f;
float pitch      =   0.0f;
float lastX      = 400.0f;
float lastY      = 300.0f;
bool firstMouse  = true;
bool mouseActive = false;


//egér mouse callback 
void mouseCallback(GLFWwindow* window, double xpos, double ypos)
{
    if (!mouseActive) return;  // ha nincs aktiválva, ne csináljon semmit

    if (firstMouse) {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
        return;
    }

    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos;
    lastX = xpos;
    lastY = ypos;

    float sensitivity = 0.005f;
    xoffset *= sensitivity;
    yoffset *= sensitivity;

    yaw   += xoffset;
    pitch += yoffset;

    if (pitch >  89.0f) pitch =  89.0f;
    if (pitch < -89.0f) pitch = -89.0f;

    glm::vec3 front;
    front.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
    front.y = sin(glm::radians(pitch));
    front.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
    cameraFront = glm::normalize(front);
}

// Egérgomb callback - bal kattintásra aktiválódik
void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods)
{
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
        mouseActive = true;
        firstMouse = true;  // reset hogy ne ugorjon
    }
}

float boxVertices[] = {
    -1.0f, -1.0f, -1.0f, // 0- bal alsó hátsó
    1.0f, -1.0f, -1.0f, //1- jobb alsó, hátsó
    -1.0f, 1.0f, -1.0f,//bal alsó elöl
    1.0f, 1.0f, -1.0f,//jobb alsó elöl
    -1.0f, -1.0f, 1.0f,//bal felső hátul
    1.0f, -1.0f, 1.0f,//jobb felső hátul
    -1.0f, 1.0f, 1.0f, //bal feső elöl
    1.0f, 1.0f, 1.0f//jobb felső elöl
};

unsigned int boxIndices[] = {
    // alsó lap 4 éle
    0, 1,
    0, 2,
    1, 3,
    2, 3,
    // felső lap 4 éle
    4, 5,
    4, 6,
    5, 7,
    6, 7,
    // összekötő 4 él
    0, 4,
    1, 5,
    2, 6,
    3, 7
};

int main(){
    srand(time(0));

    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);



    GLFWwindow* window = glfwCreateWindow(800, 600, "Részecske szimuláció!", nullptr, nullptr);
    glfwMakeContextCurrent(window);
    gladLoadGLLoader((GLADloadproc)glfwGetProcAddress);
    //GUI ablak:
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");
    ImGui::StyleColorsDark();

    //egésr callback regisztrálása
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    glfwSetCursorPosCallback(window, mouseCallback);
    glfwSetMouseButtonCallback(window, mouseButtonCallback);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);  // ← átlátszóság
    glEnable(GL_DEPTH_TEST);                             // ← 3D takarás

    //gömb geometriák generálása

    //H2 gömb- kisebb
    auto H2Vertices = generateSphere(0.08f, 16, 16);
    unsigned int H2VAO, H2VBO;
    setupMesh(H2VAO, H2VBO, H2Vertices);

    //Cl2 gömb - nagyobb
    auto Cl2Vertices = generateSphere(0.14f, 16, 16);
    unsigned int Cl2VAO, Cl2VBO;
    setupMesh(Cl2VAO, Cl2VBO, Cl2Vertices);



    //dobozgeometriák 
    unsigned int boxVAO, boxVBO, boxEBO;
    glGenVertexArrays(1, &boxVAO);
    glGenBuffers(1, &boxVBO);
    glGenBuffers(1, &boxEBO);

    glBindVertexArray(boxVAO);

    glBindBuffer(GL_ARRAY_BUFFER, boxVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(boxVertices), boxVertices, GL_STATIC_DRAW);
    //EBO feltöltése

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, boxEBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(boxIndices), boxIndices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3* sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    

    
    

    //shaderek összeállítása
    //vertex
    unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, nullptr);
    glCompileShader(vertexShader);

    //fragment
    unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, nullptr);
    glCompileShader(fragmentShader);

    //shaderek összerakása
    unsigned int shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);

    //törlés
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    //unifromlocationök elkérése

    int modelLoc = glGetUniformLocation(shaderProgram, "model");
    int viewLoc = glGetUniformLocation(shaderProgram, "view");
    int projectionLoc = glGetUniformLocation(shaderProgram, "projection");
    int colorLoc     = glGetUniformLocation(shaderProgram, "color");
    int alphaLoc = glGetUniformLocation(shaderProgram, "alpha");

    //perspektíva beállítás
    glm::mat4 projection = glm::perspective(
        glm::radians(45.0f),
        800.0f / 600.0f,
        0.1f,
        100.0f
    );

    //last time
    float lastTime = glfwGetTime();

    //partice sys létrehozása
    particleSystem ps;
//-----------------------------------------------------spawnolás---------------    

    // H₂ molekulák
    for (int i = 0; i < 10; i++)
        ps.hozzaadMolekula(randomFloat(-0.8f, 0.8f),
                        randomFloat(-0.8f, 0.8f),
                        randomFloat(-0.8f, 0.8f),
                        1.0f, 0.08f, 0);

    // Cl₂ molekulák
    for (int i = 0; i < 10; i++)
        ps.hozzaadMolekula(randomFloat(-0.8f, 0.8f),
                        randomFloat(-0.8f, 0.8f),
                        randomFloat(-0.8f, 0.8f),
                        35.0f, 0.14f, 1);

    // szabad gyökök
    for (int i = 0; i < 3; i++)
        ps.hozzaad(randomFloat(-0.8f, 0.8f),
                randomFloat(-0.8f, 0.8f),
                randomFloat(-0.8f, 0.8f),
                1.0f, 0.08f, 0);  // H gyök

    for (int i = 0; i < 3; i++)
        ps.hozzaad(randomFloat(-0.8f, 0.8f),
                randomFloat(-0.8f, 0.8f),
                randomFloat(-0.8f, 0.8f),
                35.0f, 0.14f, 1);  // Cl gyök


float kiirasTimer = 0.0f;

    // fő loop
    while (!glfwWindowShouldClose(window))
{
    float currentTime = glfwGetTime();
    float deltaTime = currentTime - lastTime;
    lastTime = currentTime;

    // fizika frissítése
    ps.frissit(deltaTime);

    // wasd mozgás
    float speed = 2.5f * deltaTime;
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        cameraPos += speed * cameraFront;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        cameraPos -= speed * cameraFront;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        cameraPos -= glm::normalize(glm::cross(cameraFront, cameraUp)) * speed;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        cameraPos += glm::normalize(glm::cross(cameraFront, cameraUp)) * speed;

    //fel-le mozgás
    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS)
        cameraPos += speed * cameraUp;
    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS)
        cameraPos -= speed * cameraUp;

    //kamera beállítása:
    glm::mat4 view = glm::lookAt(
        cameraPos, //kamera pozicioja
        cameraPos + cameraFront, //hova néz
        cameraUp //fel irány
    );

   

    // képernyő törlése
    glClearColor(0.05f, 0.05f, 0.1f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glUseProgram(shaderProgram);
    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));

    // ── ImGui új képkocka ──
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    // ── HUD ablak ──
    ImGuiIO& io = ImGui::GetIO();
    ImGui::SetNextWindowPos(
        ImVec2(io.DisplaySize.x - 200.0f, 10.0f),
        ImGuiCond_Always
    );
    ImGui::SetNextWindowSize(ImVec2(190.0f, 60.0f), ImGuiCond_Always);
    ImGui::SetNextWindowBgAlpha(0.6f);
    ImGui::Begin("##hud", nullptr,
        ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoResize   |
        ImGuiWindowFlags_NoMove     |
        ImGuiWindowFlags_NoInputs
    );
    ImGui::TextColored(ImVec4(0.4f, 1.0f, 0.4f, 1.0f), "HCl most:");
    ImGui::SameLine();
    ImGui::Text("%d", ps.HCljelenleg());
    ImGui::End();

     

    //rajzolás
    // rajzolás - EGY loop!
    for (const auto& p : ps.getReszecskek()) {
            if (p.elet <= 0) continue;

            // energia alapú élénkülés
            float t = glm::clamp((float)p.utkozesSzam / 20.0f, 0.0f, 1.0f);

            // szín típus alapján
            glm::vec3 alapSzin;
            if (p.tipus == 0) alapSzin = {1.0f, 1.0f, 1.0f};  // H → fehér
            else              alapSzin = {1.0f, 0.1f, 0.1f};  // Cl → piros

            glm::vec3 szin = glm::mix(alapSzin * 0.2f, alapSzin, t);
            glUniform3f(colorLoc, szin.r, szin.g, szin.b);
            glUniform1f(alphaLoc, 1.0f);

            // model mátrix
            glm::mat4 model = glm::mat4(1.0f);
            model = glm::translate(model, glm::vec3(p.x, p.y, p.z));
            glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));

            // VAO típus alapján
            if (p.tipus == 0) {
                glBindVertexArray(H2VAO);
                glDrawArrays(GL_TRIANGLES, 0, H2Vertices.size() / 3);
            } else {
                glBindVertexArray(Cl2VAO);
                glDrawArrays(GL_TRIANGLES, 0, Cl2Vertices.size() / 3);
            }
        }

    
        //doboz rajzolása
        glm::mat4 boxModel = glm::mat4(1.0f);
        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(boxModel));
        glUniform3f(colorLoc, 0.5f, 0.5f, 0.5f); //szürke
        glUniform1f(alphaLoc, 1.0f);
        glBindVertexArray(boxVAO);
        glDrawElements(GL_LINES, 24, GL_UNSIGNED_INT, 0);


        // ── ImGui renderelés ──
        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());  
        
        //megmutatás
        glfwSwapBuffers(window);
        //input figyelés
        glfwPollEvents();

        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
            glfwSetWindowShouldClose(window, true);
        
     
        
        kiirasTimer += deltaTime;
        if (kiirasTimer >=1.0f)
        {
            std::cout<< "HCl molekulák most: " << ps.HCljelenleg() << '\n';
            kiirasTimer = 0.0f;
        }

}
//GUI cleanup
ImGui_ImplOpenGL3_Shutdown();
ImGui_ImplGlfw_Shutdown();
ImGui::DestroyContext();


glfwTerminate();
return 0;
}