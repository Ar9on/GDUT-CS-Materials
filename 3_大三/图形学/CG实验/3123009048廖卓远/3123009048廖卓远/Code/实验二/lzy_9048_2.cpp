#define _CRT_SECURE_NO_WARNINGS
#pragma warning(disable: 6385)

#include <GL/freeglut.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <iostream>
using namespace std;

// ==================== 全局变量 ====================
// 窗口尺寸
const int lzy_WIDTH = 800;
const int lzy_HEIGHT = 600;
const float lzy_PI = 3.1415926f;

// 摄像机控制（世界坐标系到观察坐标系的变换）
float lzy_camAngleX = 25.0f;
float lzy_camAngleY = 45.0f;
float lzy_camDistance = 14.0f;
int lzy_mouseX = 0;
int lzy_mouseY = 0;
bool lzy_mousePressed = false;

// 光源位置（教案8.2 点光源）
float lzy_lightAngle = 0.0f;
float lzy_lightX = 5.0f;
float lzy_lightY = 8.0f;
float lzy_lightZ = 5.0f;

// 纹理ID（教案8.4 纹理映射）
GLuint lzy_textureID = 0;

void lzy_zoomCamera(float delta) {
    lzy_camDistance += delta;

    if (lzy_camDistance < 4.0f) {
        lzy_camDistance = 4.0f;
    }
    if (lzy_camDistance > 40.0f) {
        lzy_camDistance = 40.0f;
    }

    glutPostRedisplay();
}

// ==================== BMP纹理加载函数 ====================
// 教案8.4.2 图像纹理：读取BMP文件，解析文件头，转换BGR→RGB
unsigned char* lzy_loadBMP(const char* filename, int* width, int* height) {

    FILE* file = fopen(filename, "rb");
    if (!file) {
        cout << "Error: cannot open " << filename << endl;
        return NULL;
    }

    // 读取BMP文件头（54字节）
    unsigned char header[54];
    if (fread(header, 1, 54, file) != 54 || header[0] != 'B' || header[1] != 'M') {
        cout << "Error: invalid BMP file" << endl;
        fclose(file);
        return NULL;
    }

    // 解析图像宽度和高度
    *width = *(int*)&header[18];
    *height = *(int*)&header[22];
    short bitsPerPixel = *(short*)&header[28];
    if (*width <= 0 || *height <= 0 || bitsPerPixel != 24) {
        cout << "Error: texture.bmp must be a 24-bit BMP image" << endl;
        fclose(file);
        return NULL;
    }

    cout << "BMP size: " << *width << " x " << *height << endl;

    // 计算每行像素所占字节数（BMP要求4字节对齐）
    int rowSize = (*width * 3 + 3) & ~3;
    int imageSize = rowSize * *height;
    unsigned char* bgrData = new unsigned char[imageSize];
    fread(bgrData, 1, imageSize, file);
    fclose(file);

    // 读取像素数据（BMP存储顺序：从下到上，从左到右，BGR格式）
    unsigned char* rgbData = new unsigned char[(*width) * (*height) * 3];
    for (int y = 0; y < *height; y++) {
        for (int x = 0; x < *width; x++) {
            int srcY = *height - 1 - y;
            int srcIdx = srcY * rowSize + x * 3;
            int dstIdx = (y * (*width) + x) * 3;

            // BGR -> RGB 转换
            rgbData[dstIdx + 0] = bgrData[srcIdx + 2];
            rgbData[dstIdx + 1] = bgrData[srcIdx + 1];
            rgbData[dstIdx + 2] = bgrData[srcIdx + 0];
        }
    }

    delete[] bgrData;
    return rgbData;
}

// ==================== 初始化OpenGL ====================
void lzy_init() {
    //设置窗口背景色
    glClearColor(0.78f, 0.86f, 0.94f, 1.0f);

    //启动Z-buffer
    glEnable(GL_DEPTH_TEST);

    //启用光照和0号光源
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);

    //自动归一化法向量
    glEnable(GL_NORMALIZE);

    //启用背面剔除
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);

    GLfloat ambient[] = { 0.30f, 0.30f, 0.30f, 1.0f };
    GLfloat diffuse[] = { 0.85f, 0.85f, 0.85f, 1.0f };
    GLfloat specular[] = { 1.00f, 1.00f, 1.00f, 1.0f };

    glLightfv(GL_LIGHT0, GL_AMBIENT, ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, diffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, specular);
    glShadeModel(GL_SMOOTH);
}

// ==================== 材质设置 ====================
//材质属性由环境反射率ka、漫反射率kd、镜面反射率ks和高光指数n组成
// 请完成：金属材质函数（用于柱子）
// 提示：使用 glMaterialfv 和 glMaterialf
// 提示：金属材质参考值 ka≈0.2, kd≈0.4, ks≈0.9, n≈100

void lzy_setMetalMaterial() {
    // 请定义环境光反射率数组 ambient
    // 请定义漫反射率数组 diffuse
    // 请定义镜面反射率数组 specular
    // 请调用 glMaterialfv 设置环境光
    // 请调用 glMaterialfv 设置漫反射光
    // 请调用 glMaterialfv 设置镜面反射光
    // 请调用 glMaterialf 设置高光指数

    GLfloat ambient[] = { 0.20f, 0.20f, 0.22f, 1.0f };
    GLfloat diffuse[] = { 0.40f, 0.40f, 0.45f, 1.0f };
    GLfloat specular[] = { 0.90f, 0.90f, 0.95f, 1.0f };

    glMaterialfv(GL_FRONT, GL_AMBIENT, ambient);
    glMaterialfv(GL_FRONT, GL_DIFFUSE, diffuse);
    glMaterialfv(GL_FRONT, GL_SPECULAR, specular);
    glMaterialf(GL_FRONT, GL_SHININESS, 100.0f);
}


// 请完成：彩色材质函数（用于圆盘）- 塑料质感，高光较弱
// 参数：r,g,b 为颜色（0-1），shininess 为高光指数，默认30
// 提示：环境光 = 颜色 × 0.3，漫反射 = 颜色 × 0.7，镜面反射 = 灰色 × 0.3
// 提示：使用 glMaterialfv 和 glMaterialf
void lzy_setColoredMaterial(float r, float g, float b, float shininess = 30.0f) {
    // 请定义 ambient 数组（颜色 × 0.3）
    // 请定义 diffuse 数组（颜色 × 0.7）
    // 请定义 specular 数组（{0.3, 0.3, 0.3, 1.0}）
    // 请调用 glMaterialfv 设置环境光
    // 请调用 glMaterialfv 设置漫反射光
    // 请调用 glMaterialfv 设置镜面反射光
    // 请调用 glMaterialf 设置高光指数
 
    GLfloat ambient[] = { r * 0.30f, g * 0.30f, b * 0.30f, 1.0f };
    GLfloat diffuse[] = { r * 0.70f, g * 0.70f, b * 0.70f, 1.0f };
    GLfloat specular[] = { 0.30f, 0.30f, 0.30f, 1.0f };

    glMaterialfv(GL_FRONT, GL_AMBIENT, ambient);
    glMaterialfv(GL_FRONT, GL_DIFFUSE, diffuse);
    glMaterialfv(GL_FRONT, GL_SPECULAR, specular);
    glMaterialf(GL_FRONT, GL_SHININESS, shininess);
}

// ==================== 绘制圆柱体 ====================
//曲面体消隐 - 将曲面离散化成小平面网格
void lzy_drawCylinder(float radius, float height, int slices) {
    float angleStep = 2.0f * lzy_PI / slices;//计算每段的角度

    // 侧面（四边形带）
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= slices; i++) {
        float angle = i * angleStep;
        float x = radius * cos(angle);
        float z = radius * sin(angle);

        // 教案8.2.4：法向量用于漫反射计算
        glNormal3f(cos(angle), 0.0f, sin(angle));
        glVertex3f(x, -height / 2.0f, z);
        glVertex3f(x, height / 2.0f, z);
    }
    glEnd();

    // 底面（三角形扇）
    glBegin(GL_TRIANGLE_FAN);
    glNormal3f(0.0f, -1.0f, 0.0f);
    glVertex3f(0.0f, -height / 2.0f, 0.0f);
    for (int i = slices; i >= 0; i--) {
        float angle = i * angleStep;
        glVertex3f(radius * cos(angle), -height / 2.0f, radius * sin(angle));
    }
    glEnd();

    // TODO：请仿照底面，完成顶面的绘制
    // 提示：法向量改为 (0, 1, 0)，y坐标改为 +height/2
    // 提示：顶面也是一个三角形扇，中心点 (0, height/2, 0)
    glBegin(GL_TRIANGLE_FAN);
    glNormal3f(0.0f, 1.0f, 0.0f);
    glVertex3f(0.0f, height / 2.0f, 0.0f);
    for (int i = slices; i >= 0; i--) {
        float angle = i * angleStep;
        glVertex3f(radius * cos(angle), height / 2.0f, radius * sin(angle));
    }
    glEnd();
}

void lzy_drawDisk(float radius, float thickness) {
    lzy_drawCylinder(radius, thickness, 30);
}

// ==================== 绘制带纹理的立方体（底座） ====================
// 教案7.3.1：三表结构 - 立方体由6个面、8个顶点组成
// 教案8.4：纹理坐标(u,v)映射
void lzy_drawTexturedCube(float width, float height, float depth) {

    float w = width / 2.0f;
    float h = height / 2.0f;
    float d = depth / 2.0f;

    glBegin(GL_QUADS);
    // 前面 (z = +d)
    glNormal3f(0.0f, 0.0f, 1.0f);//  法向量朝前
    glTexCoord2f(0.0f, 0.0f); glVertex3f(-w, -h, d);
    glTexCoord2f(4.0f, 0.0f); glVertex3f(w, -h, d);
    glTexCoord2f(4.0f, 1.0f); glVertex3f(w, h, d);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(-w, h, d);
    // 后面 (z = -d)
    glNormal3f(0.0f, 0.0f, -1.0f);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(-w, -h, -d);
    glTexCoord2f(4.0f, 0.0f); glVertex3f(-w, h, -d);
    glTexCoord2f(4.0f, 1.0f); glVertex3f(w, h, -d);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(w, -h, -d);
    // TODO：请完成左面（x = -w）的绘制
    glNormal3f(-1.0f, 0.0f, 0.0f);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(-w, -h, -d);
    glTexCoord2f(4.0f, 0.0f); glVertex3f(-w, -h, d);
    glTexCoord2f(4.0f, 1.0f); glVertex3f(-w, h, d);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(-w, h, -d);
    // TODO：请完成右面（x = +w）的绘制
    glNormal3f(1.0f, 0.0f, 0.0f);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(w, -h, -d);
    glTexCoord2f(4.0f, 0.0f); glVertex3f(w, h, -d);
    glTexCoord2f(4.0f, 1.0f); glVertex3f(w, h, d);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(w, -h, d);
    // TODO：请完成上面（y = +h）的绘制
    glNormal3f(0.0f, 1.0f, 0.0f);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(-w, h, -d);
    glTexCoord2f(4.0f, 0.0f); glVertex3f(-w, h, d);
    glTexCoord2f(4.0f, 1.0f); glVertex3f(w, h, d);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(w, h, -d);
    // TODO：请完成下面（y = -h）的绘制
    glNormal3f(0.0f, -1.0f, 0.0f);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(-w, -h, -d);
    glTexCoord2f(4.0f, 0.0f); glVertex3f(w, -h, -d);
    glTexCoord2f(4.0f, 1.0f); glVertex3f(w, -h, d);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(-w, -h, d);

    glEnd();
}

// ==================== 纹理加载 ====================
//图像纹理 - 将BMP图片映射到物体表面
// 学生需要：将自己电脑上的BMP图片重命名为 texture.bmp 放入项目文件夹
void lzy_loadTexture() {
    int width = 0;
    int height = 0;
    unsigned char* imageData = lzy_loadBMP("texture.bmp", &width, &height);
    // 调用上面实现的 BMP 加载函数加载BMP图片（学生需要准备 texture.bmp）
    if (!imageData) {
        cout << "Texture loading failed. Put a 24-bit texture.bmp in the project folder." << endl;
        return;
    }

    glGenTextures(1, &lzy_textureID);
    glBindTexture(GL_TEXTURE_2D, lzy_textureID);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, imageData);

    delete[] imageData;
    cout << "Texture loaded." << endl;
}

// ==================== 绘制整个场景 ====================
// 教案5.3：三维复合变换 - 通过平移和缩放组合
void lzy_drawScene() {
    // 1. 底座（带纹理）
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, lzy_textureID);
    lzy_setColoredMaterial(1.0f, 1.0f, 1.0f, 10.0f);
    glPushMatrix();
    glTranslatef(0.0f, -1.0f, 0.0f);
    glScalef(5.0f, 0.2f, 3.5f);
    lzy_drawTexturedCube(1.0f, 1.0f, 1.0f);
    glPopMatrix();
    glDisable(GL_TEXTURE_2D);

    // 2. 三根柱子（金属材质）
    lzy_setMetalMaterial();

    // 左柱
    glPushMatrix();
    glTranslatef(-2.0f, 0.0f, 0.0f);
    lzy_drawCylinder(0.22f, 2.4f, 30);
    glPopMatrix();

    // 中柱
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, 0.0f);
    lzy_drawCylinder(0.22f, 2.4f, 30);
    glPopMatrix();

    // 右柱
    glPushMatrix();
    glTranslatef(2.0f, 0.0f, 0.0f);
    lzy_drawCylinder(0.22f, 2.4f, 30);
    glPopMatrix();

    // 3. 圆盘
    // 红色大盘（左柱）
    lzy_setColoredMaterial(0.8f, 0.2f, 0.2f, 30.0f);
    glPushMatrix();
    glTranslatef(-2.0f, 1.0f, 0.0f);
    lzy_drawDisk(1.1f, 0.12f);
    glPopMatrix();

    //请添加绿色中盘（中柱）
    lzy_setColoredMaterial(0.2f, 0.8f, 0.2f, 30.0f);
    glPushMatrix();
    glTranslatef(0.0f, 0.8f, 0.0f);
    lzy_drawDisk(0.9f, 0.12f);
    glPopMatrix();

    //请添加蓝色小盘（右柱）
    lzy_setColoredMaterial(0.2f, 0.2f, 0.8f, 30.0f);
    glPushMatrix();
    glTranslatef(2.0f, 0.6f, 0.0f);
    lzy_drawDisk(0.7f, 0.12f);
    glPopMatrix();
}

// ==================== 显示回调 ====================
// 教案5.5：透视投影 - 实现"近大远小"效果
void lzy_display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();
    // 教案5.5.2：摄像机位置（球坐标转直角坐标）
    float radX = lzy_camAngleX * lzy_PI / 180.0f;
    float radY = lzy_camAngleY * lzy_PI / 180.0f;
    float eyeX = lzy_camDistance * sin(radY) * cos(radX);
    float eyeY = lzy_camDistance * sin(radX);
    float eyeZ = lzy_camDistance * cos(radY) * cos(radX);
    // 教案5.5.2：世界坐标系→观察坐标系变换
    gluLookAt(eyeX, eyeY, eyeZ, 0.0f, 0.5f, 0.0f, 0.0f, 1.0f, 0.0f);
    // 教案8.2.6：光源位置更新（绕Y轴旋转）
    lzy_lightX = 7.0f * cos(lzy_lightAngle);
    lzy_lightZ = 7.0f * sin(lzy_lightAngle);
    GLfloat lightPos[] = { lzy_lightX, lzy_lightY, lzy_lightZ, 1.0f };
    glLightfv(GL_LIGHT0, GL_POSITION, lightPos);
    // 绘制光源指示球（黄色小球，便于观察光源位置）
    glDisable(GL_LIGHTING);
    glColor3f(1.0f, 1.0f, 0.5f);
    glPushMatrix();
    glTranslatef(lzy_lightX, lzy_lightY, lzy_lightZ);
    glutSolidSphere(0.12f, 10, 10);
    glPopMatrix();
    glEnable(GL_LIGHTING);

    lzy_drawScene();
    glutSwapBuffers();
}

// ==================== 窗口大小变化 ====================
// 教案4.5：窗视变换 - 窗口到视区的映射
void lzy_reshape(int w, int h) {
    if (h == 0) {
        h = 1;
    }

    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0, (double)w / (double)h, 0.1, 100.0);
    glMatrixMode(GL_MODELVIEW);
}

// ==================== 鼠标交互 ====================
void lzy_mouse(int button, int state, int x, int y) {
    if (state == GLUT_DOWN) {
        if (button == 3) {
            lzy_zoomCamera(-0.6f);
            return;
        }
        if (button == 4) {
            lzy_zoomCamera(0.6f);
            return;
        }
    }

    if (button == GLUT_LEFT_BUTTON) {
        if (state == GLUT_DOWN) {
            lzy_mousePressed = true;
            lzy_mouseX = x;
            lzy_mouseY = y;
        }
        else {
            lzy_mousePressed = false;
        }
    }
}

void lzy_mouseWheel(int wheel, int direction, int x, int y) {
    if (direction > 0) {
        lzy_zoomCamera(-0.6f);
    }
    else if (direction < 0) {
        lzy_zoomCamera(0.6f);
    }
}

void lzy_motion(int x, int y) {
    if (!lzy_mousePressed) {
        return;
    }

    lzy_camAngleY += (x - lzy_mouseX) * 0.5f;
    lzy_camAngleX += (y - lzy_mouseY) * 0.5f;

    if (lzy_camAngleX > 80.0f) {
        lzy_camAngleX = 80.0f;
    }
    if (lzy_camAngleX < 10.0f) {
        lzy_camAngleX = 10.0f;
    }

    lzy_mouseX = x;
    lzy_mouseY = y;
    glutPostRedisplay();
}

// ==================== 键盘交互 ====================
void lzy_keyboard(unsigned char key, int x, int y) {
    switch (key) {
    case '+':
    case '=':
        lzy_zoomCamera(-0.5f);
        break;
    case '-':
    case '_':
        lzy_zoomCamera(0.5f);
        break;
    case 'l':
        lzy_lightAngle += 0.1f;
        break;
    case 'L':
        lzy_lightAngle -= 0.1f;
        break;
    case 27:
        exit(0);
        break;
    default:
        break;
    }

    glutPostRedisplay();
}

int main(int argc, char** argv) {
    cout << "========================================" << endl;
    cout << "三维汉诺塔 - 真实感图形程序" << endl;
    cout << "========================================" << endl;
    cout << "操作说明：" << endl;
    cout << "  鼠标左键拖拽：旋转视角" << endl;
    cout << "  +/- 键：缩放视图" << endl;
    cout << "  l/L 键：光源旋转" << endl;
    cout << "  ESC 键：退出程序" << endl;
    cout << "========================================" << endl;
    cout << "注意：请将一张24位BMP图片(texture.bmp)放入项目文件夹" << endl;
    cout << "========================================" << endl;


    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(lzy_WIDTH, lzy_HEIGHT);
    glutCreateWindow("三维汉诺塔 - 真实感图形实验");

    lzy_init();
    lzy_loadTexture();

    glutDisplayFunc(lzy_display);
    glutReshapeFunc(lzy_reshape);
    glutMouseFunc(lzy_mouse);
#ifdef FREEGLUT
    glutMouseWheelFunc(lzy_mouseWheel);
#endif
    glutMotionFunc(lzy_motion);
    glutKeyboardFunc(lzy_keyboard);

    glutMainLoop();
    return 0;
}
