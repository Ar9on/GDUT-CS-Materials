#define _CRT_SECURE_NO_WARNINGS

#include <iostream>
#include <cmath>
#include <cstring>
#include <algorithm>
#include <vector>

using namespace std;

const int lzy_WIDTH = 800;   // 画面宽度
const int lzy_HEIGHT = 600;  // 画面高度

// 颜色结构体（支持彩色输出）
struct lzy_Color {
    unsigned char r, g, b;
};

bool lzy_framebuffer[lzy_HEIGHT][lzy_WIDTH] = { false };  // 帧缓冲区（记录哪些像素被绘制）
lzy_Color lzy_framebuffer_color[lzy_HEIGHT][lzy_WIDTH]; // 彩色帧缓冲区

// 绘制像素点（支持彩色）
void lzy_drawPixel(int x, int y, unsigned char r = 255, unsigned char g = 255, unsigned char b = 255) 
{
    if (x >= 0 && x < lzy_WIDTH && y >= 0 && y < lzy_HEIGHT) 
    {
        lzy_framebuffer[y][x] = true;
        lzy_framebuffer_color[y][x] = { r, g, b };
    }
}

// 实现Bresenham直线算法
void lzy_BresenhamLine(int x0, int y0, int x1, int y1,
    unsigned char r = 255, unsigned char g = 255, unsigned char b = 255)
{
    int lzy_dx = x1 - x0;
    int lzy_dy = y1 - y0;
    //lzy_forward = 1 : x keep += 1 
    //             else y keep += 1
    bool lzy_forward = lzy_dx > lzy_dy;

    int lzy_err = lzy_forward ? -lzy_dx : -lzy_dy;

    while (true)
    {
        lzy_drawPixel(x0, y0, r, g, b);

        if (x0 == x1 && y0 == y1)
        {
            break;
        }
        if (lzy_forward)
        {
            x0 += 1;
            lzy_err = lzy_err + 2 * lzy_dy;
            if (lzy_err >= 0)
            {
                y0 += 1;
                lzy_err -= 2 * lzy_dx;
            }
        }
        else
        {
            y0 += 1;
            lzy_err = lzy_err + 2 * lzy_dx;
            if (lzy_err >= 0)
            {
                x0 += 1;
                lzy_err -= 2 * lzy_dy;
            }
        }
    }
}

// 实现中点圆算法
void lzy_MidpointSemiCircle(int cx, int cy, int r,
    unsigned char red = 255, unsigned char green = 255, unsigned char blue = 255) 
{
    int lzy_x = 0;
    int lzy_y = r;
    int lzy_d = 1 - r;


    while (lzy_x <= lzy_y) 
    {
        //圆的8个对称点
        int points[8][2] = {
            {cx + lzy_x, cy + lzy_y}, {cx - lzy_x, cy + lzy_y},
            {cx + lzy_x, cy - lzy_y}, {cx - lzy_x, cy - lzy_y},
            {cx + lzy_y, cy + lzy_x}, {cx - lzy_y, cy + lzy_x},
            {cx + lzy_y, cy - lzy_x}, {cx - lzy_y, cy - lzy_x}
        };

        for (int i = 0; i < 8; ++i) {
            int px = points[i][0];
            int py = points[i][1];

            if (py <= cy) 
            {
                lzy_drawPixel(px, py, red, green, blue);
            }
        }

        //画 1/8 的圆
        lzy_x++;
        if (lzy_d < 0)
        {
            lzy_d += 2 * lzy_x + 3;
        }
        else 
        {
            lzy_d += 2 * (lzy_x - lzy_y) + 5;
            lzy_y--;
        }
    }
}

struct Edge {
    int y_max;      // 边的最大y值
    float x;        // 当前x坐标
    float dx;       // 斜率的倒数
    Edge* next;     // 链表指针
};

// 将边按x递增顺序插入链表
void lzy_insertEdge(Edge*& head, Edge* e) {
    if (head == nullptr || e->x < head->x)
    {
        e->next = head;
        head = e;
        return;
    }

    Edge* lzy_curr = head;
    while (lzy_curr->next != nullptr && lzy_curr->next->x <= e->x) {
        lzy_curr = lzy_curr->next;
    }

    e->next = lzy_curr->next;
    lzy_curr->next = e;
}

// 删除 y_max == y 的边
void lzy_deleteEdges(Edge*& head, int y) {

    while (head != nullptr && head->y_max == y) 
    {
        Edge* lzy_temp = head;
        head = head->next;
        delete lzy_temp; 
    }

    if (head == nullptr) return;

    Edge* lzy_curr = head;
    while (lzy_curr->next != nullptr)
    {
        if (lzy_curr->next->y_max == y)
        {
            Edge* lzy_temp = lzy_curr->next;
            lzy_curr->next = lzy_temp->next;
            delete lzy_temp;
        }
        else
        {
            lzy_curr = lzy_curr->next;
        }
    }
}

// 更新所有边的 x 坐标
void lzy_updateX(Edge* head) {

    Edge* lzy_curr = head;
    // 遍历所有边，当前 x 加上斜率的倒数 dx
    while (lzy_curr != nullptr) 
    {
        lzy_curr->x += lzy_curr->dx;
        lzy_curr = lzy_curr->next;
    }
}

// 使用有效边表填充矩形
void lzy_fillRectangle(int x1, int y1, int x2, int y2,
    unsigned char r, unsigned char g, unsigned char b) {
    // 提示：需要建立桶表、初始化AET、扫描填充
    // 确保 y1 <= y2, x1 <= x2
    if (y1 > y2) swap(y1, y2);
    if (x1 > x2) swap(x1, x2);

    // 新建桶表
    Edge* bucket[lzy_HEIGHT] = { nullptr };

    // 添加左边（垂直边，dx = 0）
    Edge* leftEdge = new Edge{ y2, (float)x1, 0.0f, nullptr };
    // 添加右边（垂直边，dx = 0）
    Edge* rightEdge = new Edge{ y2, (float)x2, 0.0f, nullptr };
    lzy_insertEdge(bucket[y1], leftEdge);
    lzy_insertEdge(bucket[y1], rightEdge);

    // 活性边表 AET
    Edge* AET = nullptr;

    // 扫描填充
    for (int y = y1; y < y2; y++) {
        // 将桶中当前扫描线的边加入 AET
        if (bucket[y]) {
            Edge* e = bucket[y];
            while (e) {
                Edge* next = e->next;
                lzy_insertEdge(AET, e);
                e = next;
            }
            bucket[y] = nullptr;
        }

        // 删除 y_max == y 的边
        lzy_deleteEdges(AET, y);

        
        // 填充
        Edge* p = AET;
        while (p && p->next) {
            int x_start = (int)round(p->x);
            int x_end = (int)round(p->next->x);
            for (int x = x_start; x <= x_end; x++) {
                lzy_drawPixel(x, y, r, g, b);
            }
            p = p->next->next;
        }

        // 5. 更新 x 坐标
        lzy_updateX(AET);
    }

    while (AET) {
        Edge* tmp = AET;
        AET = AET->next;
        delete tmp;
    }
}

// 绘制矩形边框（调用4次 BresenhamLine）
void lzy_drawRectangle(int x1, int y1, int x2, int y2,
    unsigned char r = 0, unsigned char g = 0, unsigned char b = 0) 
{
    // 请在这里填写代码
    int lzy_left = min(x1, x2);
    int lzy_right = max(x1, x2);
    int lzy_top = min(y1, y2);
    int lzy_bottom = max(y1, y2);

    lzy_BresenhamLine(lzy_left, lzy_top, lzy_right, lzy_top, r, g, b);       
    lzy_BresenhamLine(lzy_left, lzy_bottom, lzy_right, lzy_bottom, r, g, b); 
    lzy_BresenhamLine(lzy_left, lzy_top, lzy_left, lzy_bottom, r, g, b);     
    lzy_BresenhamLine(lzy_right, lzy_top, lzy_right, lzy_bottom, r, g, b);
}

// 按照坐标参数绘制汉诺塔
void lzy_drawHanio() {
    // 1. 底座：填充棕色，边框黑色，坐标 (50,530) 到 (550,540)
    lzy_fillRectangle(50, 530, 550, 540, 139, 69, 19);
    lzy_drawRectangle(50, 530, 550, 540, 0, 0, 0);

    // 2. 柱子：左右竖线 (290,200)-(290,530) 和 (310,200)-(310,530)，灰色
    lzy_fillRectangle(290, 200, 310, 530, 255, 255, 255); // 浅灰色填充
    lzy_BresenhamLine(290, 200, 290, 530, 105, 105, 105); // 左深灰边线
    lzy_BresenhamLine(310, 200, 310, 530, 105, 105, 105); // 右深灰边线

    // 3. 柱子顶部半圆：圆心(300,200)，半径10，灰色
    lzy_MidpointSemiCircle(300, 200, 10, 105, 105, 105);

    // 4. 圆盘1（红色）：(200,510) 到 (400,530)
    lzy_fillRectangle(200, 510, 400, 530, 255, 0, 0);
    lzy_drawRectangle(200, 510, 400, 530, 0, 0, 0); // 加黑边框显得有立体感

    // 5. 圆盘2（绿色）：(240,490) 到 (360,510)
    lzy_fillRectangle(240, 490, 360, 510, 0, 255, 0);
    lzy_drawRectangle(240, 490, 360, 510, 0, 0, 0);

    // 6. 圆盘3（蓝色）：(280,470) 到 (320,490)
    lzy_fillRectangle(280, 470, 320, 490, 0, 0, 255);
    lzy_drawRectangle(280, 470, 320, 490, 0, 0, 0);
}

// ==================== BMP图片输出函数 ====================
/**
* 将帧缓冲区保存为BMP格式图片（24位真彩色）
* BMP格式：文件头(14字节) + 信息头(40字节) + 像素数据(从下到上，从左到右，BGR顺序)
*/
void lzy_saveBMP(const char* filename) {
    FILE* f = fopen(filename, "wb");
    if (!f) {
        cout << "错误：无法创建文件" << endl;
        return;
    }

    // 计算每行像素所占字节数（BMP要求每行4字节对齐）
    int rowSize = (lzy_WIDTH * 3 + 3) & ~3;  // 每行字节数，4字节对齐
    int imageSize = rowSize * lzy_HEIGHT;    // 图像数据总大小

    // 1. BMP文件头 (14字节)
    unsigned char bmpFileHeader[14] = {
        0x42, 0x4D,              // 类型 'BM'
        0, 0, 0, 0,              // 文件大小（稍后填充）
        0, 0, 0, 0,              // 保留字段
        54, 0, 0, 0              // 数据偏移量（文件头+信息头=54字节）
    };

    // 计算文件总大小
    int fileSize = 14 + 40 + imageSize;
    bmpFileHeader[2] = (unsigned char)(fileSize);
    bmpFileHeader[3] = (unsigned char)(fileSize >> 8);
    bmpFileHeader[4] = (unsigned char)(fileSize >> 16);
    bmpFileHeader[5] = (unsigned char)(fileSize >> 24);

    fwrite(bmpFileHeader, 1, 14, f);

    // 2. BMP信息头 (40字节)
    unsigned char bmpInfoHeader[40] = {
        40, 0, 0, 0,             // 信息头大小
        0, 0, 0, 0,              // 图像宽度（稍后填充）
        0, 0, 0, 0,              // 图像高度（稍后填充）
        1, 0,                    // 颜色平面数
        24, 0,                   // 每像素位数（24位真彩色）
        0, 0, 0, 0,              // 压缩方式（0=不压缩）
        0, 0, 0, 0,              // 图像数据大小（稍后填充）
        0, 0, 0, 0,              // 水平分辨率（像素/米）
        0, 0, 0, 0,              // 垂直分辨率（像素/米）
        0, 0, 0, 0,              // 调色板颜色数
        0, 0, 0, 0               // 重要颜色数
    };

    // 填充宽度
    bmpInfoHeader[4] = (unsigned char)(lzy_WIDTH);
    bmpInfoHeader[5] = (unsigned char)(lzy_WIDTH >> 8);
    bmpInfoHeader[6] = (unsigned char)(lzy_WIDTH >> 16);
    bmpInfoHeader[7] = (unsigned char)(lzy_WIDTH >> 24);

    // 填充高度（正数表示从下到上存储）
    bmpInfoHeader[8] = (unsigned char)(lzy_HEIGHT);
    bmpInfoHeader[9] = (unsigned char)(lzy_HEIGHT >> 8);
    bmpInfoHeader[10] = (unsigned char)(lzy_HEIGHT >> 16);
    bmpInfoHeader[11] = (unsigned char)(lzy_HEIGHT >> 24);

    // 填充图像数据大小
    bmpInfoHeader[20] = (unsigned char)(imageSize);
    bmpInfoHeader[21] = (unsigned char)(imageSize >> 8);
    bmpInfoHeader[22] = (unsigned char)(imageSize >> 16);
    bmpInfoHeader[23] = (unsigned char)(imageSize >> 24);

    fwrite(bmpInfoHeader, 1, 40, f);

    // 3. 写入像素数据（BMP格式：从下到上，从左到右，BGR顺序）
    vector<unsigned char> rowData(rowSize, 0);  // 每行数据缓冲区

    for (int y = lzy_HEIGHT - 1; y >= 0; y--) {  // 从最后一行开始（BMP要求）
        int rowIndex = 0;
        for (int x = 0; x < lzy_WIDTH; x++) {
            unsigned char r, g, b;

            if (lzy_framebuffer[y][x]) {
                // 绘制过的像素使用存储的颜色
                r = lzy_framebuffer_color[y][x].r;
                g = lzy_framebuffer_color[y][x].g;
                b = lzy_framebuffer_color[y][x].b;
            }
            else {
                // 未绘制的像素设为白色背景
                r = 255;
                g = 255;
                b = 255;
            }

            // BMP 存储顺序为 B, G, R
            rowData[rowIndex++] = b;
            rowData[rowIndex++] = g;
            rowData[rowIndex++] = r;
        }
        // 写入当前行数据
        fwrite(rowData.data(), 1, rowSize, f);
    }

    fclose(f);
    cout << "已生成图片: " << filename << endl;
}

int main() {
    // 初始化帧缓冲区
    memset(lzy_framebuffer, 0, sizeof(lzy_framebuffer));
    memset(lzy_framebuffer_color, 0, sizeof(lzy_framebuffer_color));

    cout << "开始绘制汉诺塔场景..." << endl;
    // TODO: 调用绘制函数
    lzy_drawHanio();
    // TODO: 保存图片
    lzy_saveBMP("hanoi.bmp");

    cout << "绘制完成！" << endl;
    return 0;
}