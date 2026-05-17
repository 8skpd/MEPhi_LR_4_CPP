#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <iostream>
#include <string>
#include <stdexcept>

// ЗАГОЛОВКИ ИЗ ЛАБЫ
#include "Sequence.h"
#include "ArraySequence.h"
#include "Streams.h"
#include "StreamSorter.h"

struct FlowBlock {
    int value;
    double x, y;
    double targetX, targetY;
    SDL_Color color;
    bool active;
};

class StreamViz {
private:
    SDL_Window* window;
    SDL_Renderer* renderer;
    TTF_Font* font;
    bool running;
    int width, height;

    Sequence<int>* sourceData;       // Источник для ReadOnlyStream
    ReadOnlyStream<int>* readStream; // Вводной поток
    WriteOnlyStream<int>* writeStream; // Выводной поток
    StreamSorter<int>* sorter;

    std::string inputBuffer;
    bool animating;
    int animStep;
    FlowBlock activeBlock;

public:
    StreamViz(int w, int h) : width(w), height(h), running(true), animating(false), animStep(0) 
    {
        SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS);
        TTF_Init();
        window = SDL_CreateWindow("Stream I/O Visualization", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, w, h, 0);
        renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
        font = TTF_OpenFont("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf", 20);
        
        // Инициализация стримов и сортировщика
        sourceData = new MutableArraySequence<int>();
        readStream = new ReadOnlyStream<int>(sourceData);
        writeStream = new WriteOnlyStream<int>();
        sorter = new StreamSorter<int>();
        
        readStream->Open();
        writeStream->Open();
    }

    ~StreamViz() {
        readStream->Close(); writeStream->Close();
        delete readStream;
        delete writeStream;
        delete sourceData;
        delete sorter;
        if (font) TTF_CloseFont(font);
        if (renderer) SDL_DestroyRenderer(renderer);
        if (window) SDL_DestroyWindow(window);
        TTF_Quit(); SDL_Quit();
    }

    void run() {
        SDL_StartTextInput();
        while (running) {
            handleEvents();
            updateFlow();
            render();
            SDL_Delay(16);
        }
        SDL_StopTextInput();
    }

private:
    void handleEvents() {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = false;
            if (e.type == SDL_KEYDOWN) {
                if (e.key.keysym.sym == SDLK_ESCAPE) running = false;
                if (e.key.keysym.sym == SDLK_RETURN || e.key.keysym.sym == SDLK_KP_ENTER) {
                    if (!inputBuffer.empty()) {
                        try {
                            int val = std::stoi(inputBuffer);
                            inputBuffer.clear();
                            processInput(val);
                        } catch (...) { inputBuffer.clear(); }
                    }
                }
                if (e.key.keysym.sym == SDLK_BACKSPACE && !inputBuffer.empty()) {
                    inputBuffer.pop_back();
                }
                if (e.key.keysym.sym == SDLK_r) reset();
            }
            if (e.type == SDL_TEXTINPUT) {
                inputBuffer += e.text.text;
            }
        }
    }

    void processInput(int val) {
        if (animating) return;

        // 1. Добавляем в источник ReadOnlyStream
        sourceData->Append(val);

        // 2. Сортируем через StreamSorter
        Sequence<int>* sortedSeq = sorter->SortSequence(sourceData);

        // 3. Записываем результат в WriteOnlyStream
        // Закрываем старый, создаём новый (имитация очистки буфера записи)
        writeStream->Close();
        delete writeStream;
        writeStream = new WriteOnlyStream<int>();
        writeStream->Open();

        for (int i = 0; i < sortedSeq->GetLength(); ++i) {
            writeStream->Write(sortedSeq->Get(i));
        }
        delete sortedSeq;

        // 4. Запускаем анимацию прохождения нового элемента через поток
        activeBlock.value = val;
        activeBlock.color = {52, 152, 219, 255}; // Синий (Console)
        activeBlock.x = 120; activeBlock.y = 120;
        activeBlock.targetX = 440; activeBlock.targetY = 120; // ReadStream
        activeBlock.active = true;
        animStep = 1;
        animating = true;
    }

    void updateFlow() {
        if (!animating) return;

        activeBlock.x += (activeBlock.targetX - activeBlock.x) * 0.12;
        activeBlock.y += (activeBlock.targetY - activeBlock.y) * 0.12;

        if (std::abs(activeBlock.x - activeBlock.targetX) < 2 && std::abs(activeBlock.y - activeBlock.targetY) < 2) {
            activeBlock.x = activeBlock.targetX;
            activeBlock.y = activeBlock.targetY;

            if (animStep == 1) {
                // Переход в WriteOnlyStream (результат)
                activeBlock.color = {46, 204, 113, 255}; // Зелёный
                activeBlock.targetX = 760;
                animStep = 2;
            } else if (animStep == 2) {
                activeBlock.active = false;
                animating = false;
                animStep = 0;
            }
        }
    }

    void render() {
        SDL_SetRenderDrawColor(renderer, 245, 245, 250, 255);
        SDL_RenderClear(renderer);

        int zoneW = 180, zoneH = 400, zoneY = 80;
        int x1 = 100, x2 = 420, x3 = 740;

        // Зоны колонок
        drawZone(x1, zoneY, zoneW, zoneH, {52, 152, 219});
        drawZone(x2, zoneY, zoneW, zoneH, {230, 126, 34});
        drawZone(x3, zoneY, zoneW, zoneH, {46, 204, 113});

        // Стрелки
        drawArrow(x1 + zoneW + 5, zoneY + zoneH/2, x2 - 5, zoneY + zoneH/2, {150, 150, 150});
        drawArrow(x2 + zoneW + 5, zoneY + zoneH/2, x3 - 5, zoneY + zoneH/2, {150, 150, 150});

        // ДАННЫЕ ИЗ СТРИМОВ 
        drawStreamInputData(x1 + 20, zoneY + 15, {52, 152, 219});
        if (activeBlock.active) drawBlock(activeBlock);
        drawStreamOutputData(x3 + 20, zoneY + 15, {46, 204, 113});

        // НАДПИСИ ПОД КОЛОНКАМИ
        renderText(x1 + 5, zoneY + zoneH + 15, "ReadOnlyStream", {52, 152, 219});
        renderText(x2 + 5, zoneY + zoneH + 15, "StreamSorter", {230, 126, 34});
        renderText(x3 + 5, zoneY + zoneH + 15, "WriteOnlyStream", {46, 204, 113});

        // ПОЛЕ ВВОДА ВНИЗУ
        int inputY = height - 110;
        SDL_Rect inputRect = {x1, inputY, zoneW + (x2-x1) + (x3-x2) + 100, 40};
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        SDL_RenderFillRect(renderer, &inputRect);
        SDL_SetRenderDrawColor(renderer, 100, 100, 110, 255);
        SDL_RenderDrawRect(renderer, &inputRect);
        
        std::string prompt = "Введите число и нажмите Enter: " + inputBuffer + "█";
        renderText(inputRect.x + 15, inputRect.y + 10, prompt.c_str(), {40, 40, 40});

        renderText(30, height - 40, "ESC : Выход | R : Сброс", {120, 120, 120});

        SDL_RenderPresent(renderer);
    }

    void drawZone(int x, int y, int w, int h, SDL_Color col) {
        SDL_SetRenderDrawColor(renderer, col.r, col.g, col.b, 255);
        SDL_Rect r = {x, y, w, h};
        SDL_RenderDrawRect(renderer, &r);
        SDL_SetRenderDrawColor(renderer, col.r, col.g, col.b, 30);
        SDL_RenderFillRect(renderer, &r);
    }

    void drawArrow(int x1, int y1, int x2, int y2, SDL_Color col) {
        SDL_SetRenderDrawColor(renderer, col.r, col.g, col.b, 255);
        SDL_RenderDrawLine(renderer, x1, y1, x2, y2);
        SDL_Point p[] = {{x2, y2}, {x2-10, y2-6}, {x2-10, y2+6}};
        SDL_RenderDrawLines(renderer, p, 3);
    }

    // Отрисовка данных ReadOnlyStream
    void drawStreamInputData(int baseX, int baseY, SDL_Color col) {
        int yOffset = 0;
        int maxOffset = 340;
        int len = sourceData->GetLength();
        int startIdx = len > 10 ? len - 10 : 0;
        
        for (int i = startIdx; i < len; ++i) {
            SDL_Rect r = {baseX, baseY + yOffset, 140, 26};
            SDL_SetRenderDrawColor(renderer, col.r, col.g, col.b, 180);
            SDL_RenderFillRect(renderer, &r);
            SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
            SDL_RenderDrawRect(renderer, &r);
            
            char buf[16]; snprintf(buf, 16, "%d", sourceData->Get(i));
            renderText(baseX + 45, baseY + yOffset + 4, buf, {255, 255, 255});
            yOffset += 30;
            if (yOffset > maxOffset) break;
        }
    }

    // Отрисовка данных WriteOnlyStream (берём из внутреннего Deque буфера)
    void drawStreamOutputData(int baseX, int baseY, SDL_Color col) {
        const Deque<int>& buf = writeStream->GetBuffer();
        int yOffset = 0;
        int maxOffset = 340;
        int len = buf.GetLength();
        int startIdx = len > 10 ? len - 10 : 0;
        
        for (int i = startIdx; i < len; ++i) {
            SDL_Rect r = {baseX, baseY + yOffset, 140, 26};
            SDL_SetRenderDrawColor(renderer, col.r, col.g, col.b, 180);
            SDL_RenderFillRect(renderer, &r);
            SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
            SDL_RenderDrawRect(renderer, &r);
            
            char bufStr[16]; snprintf(bufStr, 16, "%d", buf[i]);
            renderText(baseX + 45, baseY + yOffset + 4, bufStr, {255, 255, 255});
            yOffset += 30;
            if (yOffset > maxOffset) break;
        }
    }

    void drawBlock(const FlowBlock& b) {
        SDL_Rect r = {static_cast<int>(b.x), static_cast<int>(b.y), 140, 28};
        SDL_SetRenderDrawColor(renderer, b.color.r, b.color.g, b.color.b, 255);
        SDL_RenderFillRect(renderer, &r);
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        SDL_RenderDrawRect(renderer, &r);
        char buf[16]; snprintf(buf, 16, "%d", b.value);
        renderText(static_cast<int>(b.x) + 45, static_cast<int>(b.y) + 5, buf, {255, 255, 255});
    }

    void renderText(int x, int y, const char* text, SDL_Color color) {
        if (!font) return;
        SDL_Surface* surf = TTF_RenderUTF8_Blended(font, text, color);
        if (surf) {
            SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer, surf);
            if (tex) {
                SDL_Rect r = {x, y, surf->w, surf->h};
                SDL_RenderCopy(renderer, tex, nullptr, &r);
                SDL_DestroyTexture(tex);
            }
            SDL_FreeSurface(surf);
        }
    }

    void reset() {
        readStream->Close(); writeStream->Close();
        delete readStream; delete writeStream;
        delete sourceData;
        
        sourceData = new MutableArraySequence<int>();
        readStream = new ReadOnlyStream<int>(sourceData);
        writeStream = new WriteOnlyStream<int>();
        readStream->Open(); writeStream->Open();
        
        animating = false; animStep = 0;
        activeBlock.active = false;
        inputBuffer.clear();
    }
};

int main(int argc, char* argv[]) {
    StreamViz viz(1000, 700);
    viz.run();
    return 0;
}