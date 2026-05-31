#include"Matrix.h"
#include"easyx.h"
#include"graphics.h"
#include<thread>
#include<mutex>
#include<atomic>

#define bk 0x181818
#define red 0x0000FF
#define white 0xAAAAAA
#define low_color 0x00FF00FF
#define high_color 0x0000FF00
#define FACTOR 80
#define WIDTH (16*FACTOR)
#define HEIGHT (9*FACTOR)
#define FPS 60

float rate = 1;
#define BITS 3

std::mutex nn_mutex;
std::atomic<bool>running{ true };

COLORREF blend_color(uint32_t* t, uint32_t c)
{
    auto r1 = (((*t) & 0x000000FF) >> (8 * 0));
    auto g1 = (((*t) & 0x0000FF00) >> (8 * 1));
    auto b1 = (((*t) & 0x00FF0000) >> (8 * 2));
    auto a1 = (((*t) & 0xFF000000) >> (8 * 3));
    auto r2 = (((c) & 0x000000FF) >> (8 * 0));
    auto g2 = (((c) & 0x0000FF00) >> (8 * 1));
    auto b2 = (((c) & 0x00FF0000) >> (8 * 2));
    auto a2 = (((c) & 0xFF000000) >> (8 * 3));
    
    r1 = (r1 * (255 - a2) + r2 * a2) / 255; if (r1 > 255) r1 = 255;
    g1 = (g1 * (255 - a2) + g2 * a2) / 255; if (g1 > 255) g1 = 255;
    b1 = (b1 * (255 - a2) + b2 * a2) / 255; if (b1 > 255) b1 = 255;
    return ((((r1) & 0xFF) << (8 * 0)) | (((g1) & 0xFF) << (8 * 1)) | (((b1) & 0xFF) << (8 * 2)));
}

void nn_render_origin(NetWork& nn)
{
        int neuron_radius = 25;
        int layer_border_vpad = 50;
        int layer_border_hpad = 50;
        int nn_width = WIDTH - 2 * layer_border_hpad; 
        int nn_height = HEIGHT - 2 * layer_border_vpad;
        
        int nn_x = WIDTH/2-nn_width/2;
        int nn_y = HEIGHT / 2 - nn_height / 2;
        int arch_count = nn.count + 1;
        int layer_hpad =nn_width/arch_count;
        //cleardevice(); 
        rectangle(0, 0, WIDTH - 1, HEIGHT - 1);
        for (size_t l = 0; l < arch_count; ++l)
        {
            int layer_vpad1 = nn_height / nn.as[l].getcol();
            for (size_t i = 0; i < nn.as[l].getcol(); ++i)
            {
                int cx1 = nn_x+l*layer_hpad+layer_hpad/2;
                int cy1 = nn_y + i * layer_vpad1 + layer_vpad1/ 2;
               

                if (l + 1 < arch_count)
                {
                    int layer_vpad2 = nn_height / nn.as[l+1].getcol();
                    for (size_t j = 0; j < nn.as[l+1].getcol(); ++j)
                    {
                        int cx2=nn_x+(l+1)*layer_hpad+layer_hpad/2;
                        int cy2=nn_y+j*layer_vpad2+layer_vpad2/2;
                        uint32_t alpha = floorf(255.f * sigmoidf(nn.ws[l][i][j]));
                        uint32_t connection_color = low_color|0xFF000000; 
                        setlinecolor(blend_color(&connection_color, (alpha << (8 * 3)) |high_color));
                        line(cx1, cy1, cx2, cy2);
                    }
                } 
                if (l > 0)
                {
                    uint32_t alpha = floorf(255.f * sigmoidf(nn.bs[l - 1][0][i]));
                    uint32_t neuron_color=low_color|0xFF000000;
                    setfillcolor(blend_color(&neuron_color,(alpha << (8 * 3)) | high_color));
                    solidcircle(cx1, cy1, neuron_radius);
                }
                else
                {
                    setfillcolor(0xAAAAAA);
                    solidcircle(cx1, cy1, neuron_radius);
                }
               
            }
        }
}

void nn_render(NetWork& nn,NetWork& g,Matrix& ti,Matrix& to, int train_count)
{
 
    initgraph(WIDTH, HEIGHT, EW_SHOWCONSOLE);
    setbkcolor(bk);
    setfillcolor(red);
    setlinecolor(white);
    setlinestyle(PS_SOLID,2);
    BeginBatchDraw();

        
    for(int i=0;i<train_count;++i)
    {
         DWORD frame_start_time = GetTickCount();

         static DWORD last_tick_time = GetTickCount();
         DWORD current_tick_time = GetTickCount();
         DWORD delta_tick = current_tick_time - last_tick_time;
         last_tick_time = current_tick_time;
         cleardevice();
         
         nn_render_origin(nn);

         FlushBatchDraw();

         DWORD frame_end_time = GetTickCount();
         DWORD frame_delta_time = frame_end_time - frame_start_time;
         if (frame_delta_time < 1000 / FPS)
             Sleep(1000 / FPS - frame_delta_time);

         back_prop(nn, g, ti, to);
         learn(nn, g, rate);
         std::cout<<"Cost: " << cost(nn, ti, to) << std::endl;
     }

    EndBatchDraw();

    //±£´æi
    /*LPCTSTR path = L"_img.png";
    std::wstring a = std::to_wstring(i);
    a += path;
    saveimage(a.c_str());*/
}

void render_thread(NetWork& nn)
{
    initgraph(WIDTH, HEIGHT, EW_SHOWCONSOLE);
    setbkcolor(bk);
    setfillcolor(red);
    setlinecolor(white);
    setlinestyle(PS_SOLID, 2);
    BeginBatchDraw();

    while (running)
    {
        DWORD frame_start_time = GetTickCount();

        static DWORD last_tick_time = GetTickCount();
        DWORD current_tick_time = GetTickCount();
        DWORD delta_tick = current_tick_time - last_tick_time;
        last_tick_time = current_tick_time;
        cleardevice();
        {
            std::lock_guard<std::mutex> lock(nn_mutex);
            nn_render_origin(nn);
        }
        FlushBatchDraw();

        DWORD frame_end_time = GetTickCount();
        DWORD frame_delta_time = frame_end_time - frame_start_time;
        if (frame_delta_time < 1000 / FPS)
            Sleep(1000 / FPS - frame_delta_time);

    }
    EndBatchDraw();
    closegraph();
}

int main()
{
    size_t n = 1 << BITS;
    size_t rows = n * n;
    Matrix ti(rows, BITS + BITS);
    Matrix to(rows, BITS + 1);
    for (size_t i = 0; i < ti.getrow(); ++i)
    {
        size_t x = i / n;
        size_t y = i % n;
        size_t z = x + y;
      
        for (size_t j = 0; j < BITS; ++j)
        {
            ti[i][j] = (x >> j) & 1;
            ti[i][j + BITS] = (y >> j) & 1;
            to[i][j] = (z >> j) & 1;
        }
        to[i][BITS] = z >= n;
    }
    mat_printn(ti);
    mat_printn(to);
    float rate = 1;
    std::vector<size_t> arch{ 2 * BITS, 4 * BITS + 1, BITS + 1 };
    NetWork m = create(arch, arch.size()), g = create(arch, arch.size());
    random(m, 0, 1);
    std::thread render([&]() {
        render_thread(m); });
    for (size_t i = 0; i < 10000; ++i)
    {
        {
            std::lock_guard<std::mutex>lock(nn_mutex);
            back_prop(m, g, ti, to);
            learn(m, g, rate);
        }
        std::cout << "Cost: " << cost(m, ti, to) << std::endl;
    }
    running = false;
    render.join();
    return 0;
}