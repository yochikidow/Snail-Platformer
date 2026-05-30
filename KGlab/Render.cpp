#include "Render.h"
#include "GUItextRectangle.h"
#include "MyShaders.h"
#include "ObjLoader.h"
#include "Texture.h"

#include <windows.h>
#include <GL/gl.h>
#include <GL/glu.h>
#include <iomanip>
#include <iostream>
#include <sstream>

#include <cstdlib>
#include <ctime>
#include <vector>
#include "debout.h"


// Внутренняя логика "движка"
#include "MyOGL.h"
extern OpenGL gl;
#include "Light.h"
Light light;
#include "Camera.h"
Camera camera;

bool texturing = true;
bool lightning = true;
bool alpha = true;
bool spawned = false;

// Параметры перса

double playerPosX = 0.0;
double playerPosY = 0.0;
double playerPosZ = 0.0;

double playerVelocityZ = 0.0;
bool onGround = false;

double playerSpeed = 3.0;
double playerJumpVelocity = 7.5;
double gravity = 15.0;
double playerSize = 0.5;
double playerDirection = 0;

bool isDead = false;

double score = 0;
int apple_counter = 0;
double glow_factor = 0;
double dead_alpha = 0;

double lava_index = -6;
double saved_time;
bool reverse_lava = false;

// Платформы

struct Platform {
    double x, y, z;
};

std::vector<Platform> platforms;
std::vector<Platform> apples;


void spawnCube(double x, double y, double z) {

    glPushMatrix();
    glTranslated(x, y, z);

    glBegin(GL_QUADS);
    glNormal3d(0, 0, 1);
    glTexCoord2f(0, 0);  glVertex3d(0, 0, 0.5);
    glTexCoord2f(0, 1); glVertex3d(0, 0.5, 0.5);
    glTexCoord2f(1, 1); glVertex3d(0.5, 0.5, 0.5);
    glTexCoord2f(1, 0); glVertex3d(0.5, 0, 0.5);

    glNormal3d(0, 0, -1);
    glTexCoord2f(0, 0);  glVertex3d(0, 0, 0);
    glTexCoord2f(0, 1); glVertex3d(0, 0.5, 0);
    glTexCoord2f(1, 1); glVertex3d(0.5, 0.5, 0);
    glTexCoord2f(1, 0); glVertex3d(0.5, 0, 0);

    glNormal3d(-1, 0, 0);
    glTexCoord2f(0, 0);  glVertex3d(0, 0, 0);
    glTexCoord2f(0, 1); glVertex3d(0, 0, 0.5);
    glTexCoord2f(1, 1); glVertex3d(0, 0.5, 0.5);
    glTexCoord2f(1, 0); glVertex3d(0, 0.5, 0);

    glNormal3d(1, 0, 0);
    glTexCoord2f(0, 0);  glVertex3d(0.5, 0, 0);
    glTexCoord2f(0, 1); glVertex3d(0.5, 0, 0.5);
    glTexCoord2f(1, 1); glVertex3d(0.5, 0.5, 0.5);
    glTexCoord2f(1, 0); glVertex3d(0.5, 0.5, 0);

    glNormal3d(0, -1, 0);
    glTexCoord2f(0, 0);  glVertex3d(0, 0, 0);
    glTexCoord2f(0, 1); glVertex3d(0, 0, 0.5);
    glTexCoord2f(1, 1); glVertex3d(0.5, 0, 0.5);
    glTexCoord2f(1, 0); glVertex3d(0.5, 0, 0);

    glNormal3d(0, 1, 0);
    glTexCoord2f(0, 0);  glVertex3d(0, 0.5, 0);
    glTexCoord2f(0, 1); glVertex3d(0, 0.5, 0.5);
    glTexCoord2f(1, 1); glVertex3d(0.5, 0.5, 0.5);
    glTexCoord2f(1, 0); glVertex3d(0.5, 0.5, 0);
    glEnd();

    glPopMatrix();
}

void spawnStartPlatformRow(double z) {
    int min_y = -10, max_y = 10;
    for (int i = min_y; i < max_y; i++) {
        Platform p;
        p.x = 0.0;
        p.y = 0.5 * i;
        p.z = z;
        platforms.push_back(p);
    }
}

void spawnPlatformRow(double z) {
    int min_y = -10, max_y = 10;
    int min_rand_y = -8, max_rand_y = 7;

    int hole1 = min_rand_y + rand() % (max_rand_y - min_rand_y + 1);
    int hole2 = min_rand_y + rand() % (max_rand_y - min_rand_y + 1);
    int apple = min_rand_y + rand() % (max_rand_y - min_rand_y + 1);

    for (int i = min_y; i < max_y; i++) {
        if (i == hole1 || i == hole1 + 1 || i == hole2 || i == hole2 + 1) continue;
        if (i == apple) {
            Platform a;
            a.x = 0.0;
            a.y = 0.5 * i;
            a.z = z + 0.5;
            apples.push_back(a);
        }
        Platform p;
        p.x = 0.0;
        p.y = 0.5 * i;
        p.z = z;
        platforms.push_back(p);
    }
}

bool isCollides(double y, double z, const Platform& plat) {
    double player_left = y;
    double player_right = y + playerSize;
    double player_bottom = z;
    double player_top = z + playerSize;

    double plat_left = plat.y;
    double plat_right = plat.y + 0.5;
    double plat_bottom = plat.z;
    double plat_top = plat.z + 0.5;

    return (player_left < plat_right && player_right > plat_left &&
        player_bottom < plat_top && player_top > plat_bottom);
}

void updatePlayer(double deltaTime)
{
    double tempPlayerPosY = playerPosY;
    double tempPlayerPosZ = playerPosZ;

    if (gl.isKeyPressed('A')) {
        tempPlayerPosY -= playerSpeed * deltaTime;
        playerDirection = 0;
    }
    if (gl.isKeyPressed('D')) {
        tempPlayerPosY += playerSpeed * deltaTime;
        playerDirection = 180;
    }
    if (gl.isKeyPressed('W') && onGround) {
        playerVelocityZ = playerJumpVelocity;
        onGround = false;
    }

    bool collide_y = false;
    bool collide_z = false;

    for (const Platform& plat : platforms) {
        if (isCollides(tempPlayerPosY, playerPosZ, plat) || tempPlayerPosY >= 4.5 || tempPlayerPosY <= -5) {
            collide_y = true;
            break;
        }
    }

    if (not collide_y) playerPosY = tempPlayerPosY;

    playerVelocityZ -= gravity * deltaTime;
    tempPlayerPosZ = playerPosZ + playerVelocityZ * deltaTime;

    for (const Platform& plat : platforms) {
        if (isCollides(playerPosY, tempPlayerPosZ, plat)) {
            collide_z = true;
            if (playerVelocityZ < 0 && playerPosZ >= plat.z + 0.5) {
                tempPlayerPosZ = plat.z + 0.5;
                playerVelocityZ = 0.0;
                onGround = true;
            }
            else if (playerVelocityZ > 0 && playerPosZ + playerSize <= plat.z + 0.05) {
                tempPlayerPosZ = plat.z - playerSize;
                playerVelocityZ = 0.0;
            }
            break;
        }
    }

    playerPosZ = tempPlayerPosZ;

}

// Переключение режимов освещения, текстурирования, альфа-наложения
void switchModes(OpenGL* sender, KeyEventArg arg)
{
    // Конвертируем код клавиши в букву
    auto key = LOWORD(MapVirtualKeyA(arg.key, MAPVK_VK_TO_CHAR));

    switch (key)
    {
    case 'L':
        lightning = !lightning;
        break;
    case 'T':
        texturing = !texturing;
        break;
    case 'F':
        alpha = !alpha;
        break;
    }
}

// Умножение матриц c[M1][N1] = a[M1][N1] * b[M2][N2]
template <typename T, int M1, int N1, int M2, int N2> void MatrixMultiply(const T* a, const T* b, T* c)
{
    for (int i = 0; i < M1; ++i)
    {
        for (int j = 0; j < N2; ++j)
        {
            c[i * N2 + j] = T(0);
            for (int k = 0; k < N1; ++k)
            {
                c[i * N2 + j] += a[i * N1 + k] * b[k * N2 + j];
            }
        }
    }
}

// Текстовый прямоугольник в верхнем правом углу.
// OGL не предоставляет возможности для хранения текста;
// внутри этого класса создается картинка с текстом (через GDI),
// в виде текстуры накладывается на прямоугольник и рисуется на экране.
// Это самый простой, но очень неэффективный способ написать что-либо на экране.
GuiTextRectangle text;

// ID для текстуры
GLuint texId;

ObjModel snail;
ObjModel apple_model;

Shader simple_texture_sh;
Shader snail_glow;

Texture brick1_tex;
Texture brick2_tex;
Texture brick3_tex;
Texture lava_tex;
Texture snail_tex;
Texture apple_tex;

// Выполняется один раз перед первым рендером
void initRender()
{
    light.SetPosition(7, 0, -3);
    std::srand(std::time(nullptr));

    // Настройка шейдеров
    simple_texture_sh.VshaderFileName = "shaders/v.vert";
    simple_texture_sh.FshaderFileName = "shaders/textureShader.frag";
    simple_texture_sh.LoadShaderFromFile();
    simple_texture_sh.Compile();

    snail_glow.VshaderFileName = "shaders/v.vert";
    snail_glow.FshaderFileName = "shaders/snail.frag";
    snail_glow.LoadShaderFromFile();
    snail_glow.Compile();

    if (snail_glow.program == 0) {
        MessageBoxA(NULL, "Snail glow shader compilation failed!", "Error", MB_OK);
    }

    brick1_tex.LoadTexture("textures/brick1.png");
    brick2_tex.LoadTexture("textures/brick2.png");
    brick3_tex.LoadTexture("textures/brick3.png");
    lava_tex.LoadTexture("textures/lava.png");
    snail_tex.LoadTexture("textures/snail.png");
    apple_tex.LoadTexture("textures/apple.jpg");

    snail.LoadModel("models/snail.obj_m");
    apple_model.LoadModel("models/apple.obj_m");

    //==============НАСТРОЙКА ТЕКСТУР================
    // 4 байта на хранение пикселя
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);

    //================НАСТРОЙКА КАМЕРЫ======================
    camera.caclulateCameraPos();

    // привязываем камеру к событиям "движка"
    gl.WheelEvent.reaction(&camera, &Camera::Zoom);
    //gl.MouseMovieEvent.reaction(&camera, &Camera::MouseMovie);
    //gl.MouseLeaveEvent.reaction(&camera, &Camera::MouseLeave);
    //gl.MouseLdownEvent.reaction(&camera, &Camera::MouseStartDrag);
    //gl.MouseLupEvent.reaction(&camera, &Camera::MouseStopDrag);
    //==============НАСТРОЙКА СВЕТА===========================
    // Привязываем свет к событиям "движка"
    gl.MouseMovieEvent.reaction(&light, &Light::MoveLight);
    gl.KeyDownEvent.reaction(&light, &Light::StartDrug);
    gl.KeyUpEvent.reaction(&light, &Light::StopDrug);
    //========================================================
    //====================Прочее==============================
    gl.KeyDownEvent.reaction(switchModes);
    text.setSize(512, 180);
    //========================================================

}

float view_matrix[16];
double full_time = 0;
int location = 0;


void Render(double delta_time)
{
    full_time += delta_time;

    // Настройка камеры и света
    //if (gl.isKeyPressed('F')) // если нажата F - свет из камеры
    //{
    //    light.SetPosition(camera.x(), camera.y(), camera.z());
    //}
    camera.SetUpCamera();
    // Забираем матрицу MODELVIEW сразу после установки камеры,
    // так как в ней отсутствуют трансформации glRotate
    glGetFloatv(GL_MODELVIEW_MATRIX, view_matrix);

    light.SetUpLight();

    // Рисуем оси
    //gl.DrawAxes();

    glBindTexture(GL_TEXTURE_2D, 0);

    // Включаем нормализацию нормалей
    // чтобы glScaled не влияли на них.

    glEnable(GL_NORMALIZE);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_BLEND);

    // Переключаем режимы (см void switchModes(OpenGL *sender, KeyEventArg arg))
    if (lightning)
        glEnable(GL_LIGHTING);
    if (texturing)
    {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, 0); // Сбрасываем текущую текстуру
    }

    if (alpha)
    {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }

    //=============НАСТРОЙКА МАТЕРИАЛА==============

    // Настройка материала, все что рисуется ниже будет иметь этот материал.
    // Массивы с настройками материала

    float amb[] = {1., 0.5, 0.4, 1.};
    float dif[] = {1, 0.5, 0.3, 1.};
    float spec[] = {1, 0.5, 0.3, 1.};
    float sh = 0.4f * 256;

    // Фоновая
    glMaterialfv(GL_FRONT, GL_AMBIENT, amb);
    // Дифузная
    glMaterialfv(GL_FRONT, GL_DIFFUSE, dif);
    // Зеркальная
    glMaterialfv(GL_FRONT, GL_SPECULAR, spec);
    // Размер блика
    glMaterialf(GL_FRONT, GL_SHININESS, sh);

    // Сглаживание освещения
    glShadeModel(GL_SMOOTH); // закраска по Гуро
                             //(GL_SMOOTH - плоская закраска)

    //============ РИСОВАТЬ ТУТ ==============
    

    if (playerPosZ < -2.5) {
        isDead = true;
    }

    // Фон

    brick3_tex.Bind();

    for (int i = -20; i < 20; i++) {
        for (int j = -10; j < 10; j++) {
            if (i % 4 == 0) continue;
            spawnCube(-0.5, 0.5 * i, 0.5 * j);
        }
    }

    // Боковые стенки

    brick2_tex.Bind();

    for (int i = -15; i < -10; i++) {
        for (int j = -10; j < 10; j++) {
            spawnCube(0.5, 0.5 * i, 0.5 * j);
        }
    }

    for (int i = 10; i < 15; i++) {
        for (int j = -10; j < 10; j++) {
            spawnCube(0.5, 0.5 * i, 0.5 * j);
        }
    }

    // Анимашка лавы

    if (full_time - saved_time > 0.12) {
        (lava_index < 2) ? lava_index++ : lava_index = -6;
        saved_time = full_time;
    }
    lava_tex.Bind();

    //задний фон

    double lava_bg_index = lava_index + 6;

    for (int i = -20; i < 20; i++) {
        for (int j = -10; j < 10; j++) {
            if (i % 4 == 0) {
                if (j == -lava_index) spawnCube(-0.85, 0.5 * i, 0.5 * j);
                else if (j == -lava_bg_index + 1 || j == -lava_bg_index - 1) spawnCube(-0.9, 0.5 * i, 0.5 * j);
                else if (j == -lava_bg_index + 2 || j == -lava_bg_index - 2) spawnCube(-0.95, 0.5 * i, 0.5 * j);
                else  if (j == -lava_bg_index + 3 || j == -lava_bg_index - 3) spawnCube(-0.98, 0.5 * i, 0.5 * j);
                else if (j == -lava_bg_index + 4 || j == -lava_bg_index - 4) spawnCube(-0.95, 0.5 * i, 0.5 * j);
                else if (j == -lava_bg_index + 5 || j == -lava_bg_index - 5) spawnCube(-0.9, 0.5 * i, 0.5 * j);
                else  if (j == -lava_bg_index + 6 || j == -lava_bg_index - 6) spawnCube(-0.85, 0.5 * i, 0.5 * j);
                else  if (j == -lava_bg_index + 7 || j == -lava_bg_index - 7) spawnCube(-0.9, 0.5 * i, 0.5 * j);
                else  if (j == -lava_bg_index + 8 || j == -lava_bg_index - 8) spawnCube(-0.95, 0.5 * i, 0.5 * j);
                else  if (j == -lava_bg_index + 9 || j == -lava_bg_index - 9) spawnCube(-0.98, 0.5 * i, 0.5 * j);
                else spawnCube(-1, 0.5 * i, 0.5 * j);
            }
        }
    }

    //низ

    for (int i = -15; i < 15; i++) {
        for (int j = -8; j < -4; j++) {
            if (i == lava_index) spawnCube(1, 0.5 * i, 0.5 * j + 0.1);
            else if (i == lava_index + 1 || i == lava_index - 1) spawnCube(1, 0.5 * i, 0.5 * j + 0.07);
            else if (i == lava_index + 2 || i == lava_index - 2) spawnCube(1, 0.5 * i, 0.5 * j + 0.05);
            else if (i == lava_index + 3 || i == lava_index - 3) spawnCube(1, 0.5 * i, 0.5 * j + 0.03);
            else if (i == lava_index + 6 || i == lava_index - 6) spawnCube(1, 0.5 * i, 0.5 * j + 0.03);
            else if (i == lava_index + 7 || i == lava_index - 7) spawnCube(1, 0.5 * i, 0.5 * j + 0.05);
            else if (i == lava_index + 8 || i == lava_index - 8) spawnCube(1, 0.5 * i, 0.5 * j + 0.07);
            else if (i == lava_index + 9 || i == lava_index - 9) spawnCube(1, 0.5 * i, 0.5 * j + 0.1);
            else if (i == lava_index + 10 || i == lava_index - 10) spawnCube(1, 0.5 * i, 0.5 * j + 0.07);
            else if (i == lava_index + 11 || i == lava_index - 11) spawnCube(1, 0.5 * i, 0.5 * j + 0.05);
            else if (i == lava_index + 12 || i == lava_index - 12) spawnCube(1, 0.5 * i, 0.5 * j + 0.03);
            else spawnCube(1, 0.5 * i, 0.5 * j);
        }
    }

    brick1_tex.Bind();

    // Логика опускания платформ

    double scrollSpeed = 0.7 + full_time * 0.01;

    for (int i = 0; i < platforms.size(); i++) {
        platforms[i].z -= scrollSpeed * delta_time;
    }

    for (int i = 0; i < apples.size(); i++) {
        apples[i].z -= scrollSpeed * delta_time;
    }

    std::vector<Platform> survivors;
    std::vector<Platform> apple_survivors;

    for (int i = 0; i < platforms.size(); i++) {
        if (platforms[i].z >= -5) {
            survivors.push_back(platforms[i]);
        }
    }

    for (int i = 0; i < apples.size(); i++) {
        if (apples[i].z >= -5) {
            if (not isCollides(playerPosY, playerPosZ, apples[i])) {
                apple_survivors.push_back(apples[i]);
            }
            // Съели
            else {
                score += 500, apple_counter++;
                glow_factor += 0.8;
            }

        }
    }

    platforms = survivors;
    apples = apple_survivors;

    double highestZ = -99999.0;

    for (int i = 0; i < platforms.size(); i++) {
        if (platforms[i].z > highestZ) {
            highestZ = platforms[i].z;
        }
    }

    if (platforms.size() == 0 || highestZ - playerPosZ < 3.0) {
        double newZ;
        if (platforms.size() == 0) {
            newZ = -1;
            if (not spawned) {
                spawnStartPlatformRow(newZ);
                spawned = true;
            }
            else {
                spawnPlatformRow(newZ);
            }
        }
        else {
            newZ = highestZ + 2;
        }
        spawnPlatformRow(newZ);
    }

    for (const Platform& plat : platforms) {
        spawnCube(plat.x, plat.y, plat.z);
    }

    // Спавним крутящиеся яблоки

    apple_tex.Bind();

    for (const Platform& apple : apples) {
        glPushMatrix();
        glTranslated(apple.x + 0.25, apple.y + 0.25, apple.z);
        glRotated(full_time * 50, 0, 0, 1);
        glRotated(90, 1, 0, 0);
        glScaled(0.6, 0.6, 0.6);
        apple_model.Draw();
        glPopMatrix();
    }


    glEnable(GL_LIGHTING);

    if (not isDead) {
        // Управляем улиткой

        glPushMatrix();

        glTranslated(playerPosX, playerPosY, playerPosZ);

        if (playerDirection == 0) {
            glTranslated(0.25, 0.18, 0);
        }
        else {
            glTranslated(0.25, 0.36, 0);
        }

        glScaled(0.31, 0.31, 0.31);

        glRotated(-90 + playerDirection, 0, 0, 1);
        glRotated(90, 1, 0, 0);

        // Улитка с шейдером

        snail_glow.UseShader();

        glActiveTexture(GL_TEXTURE0);
        snail_tex.Bind();

        location = glGetUniformLocationARB(snail_glow.program, "tex");
        glUniform1iARB(location, 0);

        location = glGetUniformLocationARB(snail_glow.program, "glow");
        glUniform1fARB(location, glow_factor);

        location = glGetUniformLocationARB(snail_glow.program, "time");
        glUniform1fARB(location, full_time);

        snail.Draw();

        Shader::DontUseShaders();

        glPopMatrix();

        glBindTexture(GL_TEXTURE_2D, 0);

        updatePlayer(delta_time);

        glow_factor -= delta_time * 0.5;
        if (glow_factor > 0) playerSpeed = 3 + glow_factor * 2.5;

        if (glow_factor < 0) glow_factor = 0;

        score += delta_time * 100;
        camera.setPosition(7, playerPosY * 0.2, playerPosZ * 0.2);

    }
    else {
        camera.setPosition(7, 0, -1);
        glBindTexture(GL_TEXTURE_2D, 0);
        Shader::DontUseShaders();
        glDisable(GL_LIGHTING);
        playerPosX = -100;

        dead_alpha += delta_time;
        if (dead_alpha > 1) dead_alpha = 1;

        glColor4d(0, 0, 0, dead_alpha);
        glBegin(GL_QUADS);
        glVertex3d(3, -10, -10);
        glVertex3d(3, -10, 10);
        glVertex3d(3, 10, 10);
        glVertex3d(3, 10, -10);
        glEnd();

        if (gl.isKeyPressed('R')) {
            isDead = false;
            glColor4d(0, 0, 0, 0);

            playerPosX = 0;
            playerPosY = 0;
            playerPosZ = 0;
            score = 0;
            apple_counter = 0;
            dead_alpha = 0;
            full_time = 0;
            saved_time = 0;

            platforms.clear();
            apples.clear();
            spawnStartPlatformRow(-1);
        }

    }   

    // Альфа наложение фона для красоты

    glDisable(GL_LIGHTING);
    glBindTexture(GL_TEXTURE_2D, 0);

    glColor4d(0.05, 0, 0, 0.4);
    glBegin(GL_QUADS);
    glVertex3d(0.1, -15, -15);
    glVertex3d(0.1, -15, 15);
    glVertex3d(0.1, 15, 15);
    glVertex3d(0.1, 15, -15);
    glEnd();

    glEnable(GL_LIGHTING);

    //===============================================

    // Сбрасываем все трансформации
    glLoadIdentity();
    camera.SetUpCamera();
    Shader::DontUseShaders();
    // Рисуем источник света
    light.DrawLightGizmo();

    //================Сообщение в верхнем левом углу=======================
    glActiveTexture(GL_TEXTURE0);
    // Переключаемся на матрицу проекции
    glMatrixMode(GL_PROJECTION);
    // Сохраняем текущую матрицу проекции с перспективным преобразованием
    glPushMatrix();
    // Загружаем единичную матрицу в матрицу проекции
    glLoadIdentity();

    // Устанавливаем матрицу параллельной проекции
    glOrtho(0, gl.getWidth() - 1, 0, gl.getHeight() - 1, 0, 1);

    // Переключаемся на матрицу MODELVIEW
    glMatrixMode(GL_MODELVIEW);
    // Сохраняем матрицу
    glPushMatrix();
    // Сбрасываем все трансформации и настройки камеры загрузкой единичной матрицы
    glLoadIdentity();

    // Нарисованное тут находится в 2D системе координат
    // Нижний левый угол окна - точка (0,0)
    // Верхний правый угол (ширина_окна - 1, высота_окна - 1)

    std::wstringstream ss;

    if (isDead) {
        ss << std::fixed << std::setprecision(3) << L"Вы умерли :(\n"
            << L"========================\n"
            << L"Количество очков: " << int(score) << "\n"
            << L"Съедено яблок: " << apple_counter << "\n"
            << L"\nR - Начать заново\n";
    }
    else {
        ss << std::fixed << std::setprecision(3) << L"Количество очков: " << int(score) << "\n"
            << L"Съедено яблок: " << apple_counter << "\n"
            << L"=============================\n"
            << "L - " << (lightning ? L"[вкл]выкл" : L"вкл[выкл]") << L" освещение\n"
            << "F - " << (alpha ? L"[вкл]выкл" : L"вкл[выкл]") << L" альфа-наложение\n"
            << "T - " << (texturing ? L"[вкл]выкл" : L"вкл[выкл]") << L" текстур\n";

    }

        //<< L"Координаты света: (" << std::setw(7) << light.x() << "," << std::setw(7) << light.y() << "," << std::setw(7)
        //<< light.z() << ")\n"
        //<< L"Координаты камеры: (" << std::setw(7) << camera.x() << "," << std::setw(7) << camera.y() << ","
        //<< std::setw(7) << camera.z() << ")\n"
        //<< L"Параметры камеры: R=" << std::setw(7) << camera.distance() << ", fi1=" << std::setw(7) << camera.fi1()
        //<< ", fi2=" << std::setw(7) << camera.fi2() << '\n'
        //<< L"delta_time: " << std::setprecision(5) << delta_time << '\n'
        //<< L"full_time: " << std::setprecision(2) << full_time << std::endl;


    text.setPosition(10, gl.getHeight() - 10 - 180);
    text.setText(ss.str().c_str(), 254, 254, 254);
    text.Draw();

    // Восстанавливаем матрицу проекции на перспективу, которую сохраняли ранее.
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
}
