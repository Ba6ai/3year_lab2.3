#include <windows.h>
#include <iostream>

CRITICAL_SECTION cs_area;
CRITICAL_SECTION cs_console;
double total_area = 0.0;

double a, b;
int n_threads;
int m_parts;
double coeff_A, coeff_B, coeff_C;

double f(double x) {
    return coeff_A * x * x + coeff_B * x + coeff_C;
}

struct AreaData {
    int id;
};

DWORD WINAPI calcArea(LPVOID param) {
    AreaData* p = (AreaData*)param;
    int i = p->id;
    DWORD threadId = GetCurrentThreadId();

    double step_n = (b - a) / n_threads;
    double xi = a + i * step_n;
    double xi1 = xi + step_n;

    double step_m = (xi1 - xi) / m_parts;
    double local_area = 0.0;

    for (int j = 0; j < m_parts; j++) {
        double x_mid = xi + j * step_m + step_m / 2.0;

        // Для корректной работы метода прямоугольников площадь считаем по модулю, 
        // если пользовательская функция уходит в отрицательную зону
        double f_val = f(x_mid);
        if (f_val < 0) f_val = -f_val;

        double rect_area = f_val * step_m;
        local_area += rect_area;

        EnterCriticalSection(&cs_console);
        std::cout << "[Поток ID: " << threadId << " | Номер: " << i
            << "] Шаг " << j + 1 << "/" << m_parts << ": x_mid = " << x_mid
            << ", площадь прямоугольника = " << rect_area << std::endl;
        LeaveCriticalSection(&cs_console);
    }

    EnterCriticalSection(&cs_area);
    total_area += local_area;

    EnterCriticalSection(&cs_console);
    std::cout << "[Поток ID: " << threadId << " | Номер: " << i
        << "] Шаг: прибавление локальной площади к общей. Итог: " << total_area << std::endl;
    LeaveCriticalSection(&cs_console);
    LeaveCriticalSection(&cs_area);

    return 0;
}

int main() {
    setlocale(LC_ALL, "Russian");

    std::cout << "Задание функции вида f(x) = A*x^2 + B*x + C\n";
    std::cout << "Введите коэффициент A: ";
    std::cin >> coeff_A;
    std::cout << "Введите коэффициент B: ";
    std::cin >> coeff_B;
    std::cout << "Введите коэффициент C: ";
    std::cin >> coeff_C;

    std::cout << "\nВведите начало отрезка a: ";
    std::cin >> a;
    std::cout << "Введите конец отрезка b: ";
    std::cin >> b;
    std::cout << "Введите количество частей n (количество потоков): ";
    std::cin >> n_threads;
    std::cout << "Введите количество участков разбиения m для каждого потока: ";
    std::cin >> m_parts;

    InitializeCriticalSection(&cs_area);
    InitializeCriticalSection(&cs_console);

    HANDLE* hThreads = new HANDLE[n_threads];
    AreaData* data = new AreaData[n_threads];

    for (int i = 0; i < n_threads; i++) {
        data[i].id = i;
        hThreads[i] = CreateThread(NULL, 0, calcArea, &data[i], 0, NULL);
    }

    WaitForMultipleObjects(n_threads, hThreads, TRUE, INFINITE);

    std::cout << "\nПриближенная площадь криволинейной трапеции: " << total_area << std::endl;

    for (int i = 0; i < n_threads; i++) {
        CloseHandle(hThreads[i]);
    }

    delete[] hThreads;
    delete[] data;
    DeleteCriticalSection(&cs_area);
    DeleteCriticalSection(&cs_console);

    return 0;
}