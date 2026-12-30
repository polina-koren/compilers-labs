#include <cstddef>
#include <cstdint>
#include <iostream>

struct Mixed {
    char a;
    int b;
    char c;
    double d;
    short e;
};

struct __attribute__((packed)) MixedPacked {
    char a;
    int b;
    char c;
    double d;
    short e;
};

int main() {
    const std::size_t sum_of_fields =
        sizeof(char) + sizeof(int) + sizeof(char) + sizeof(double) + sizeof(short);

    std::cout << "=== Этап 1: Выравнивание и упаковка структур ===\n\n";
    std::cout << "Сумма размеров полей: " << sum_of_fields << " байт\n\n";

    std::cout << "Обычная структура (Mixed):\n";
    std::cout << "  sizeof(Mixed)  = " << sizeof(Mixed) << " байт\n";
    std::cout << "  alignof(Mixed) = " << alignof(Mixed) << " байт\n";
    std::cout << "  Смещения полей:\n";
    std::cout << "    a (char)   : " << offsetof(Mixed, a) << "\n";
    std::cout << "    b (int)    : " << offsetof(Mixed, b) << "\n";
    std::cout << "    c (char)   : " << offsetof(Mixed, c) << "\n";
    std::cout << "    d (double) : " << offsetof(Mixed, d) << "\n";
    std::cout << "    e (short)  : " << offsetof(Mixed, e) << "\n\n";

    std::cout << "Упакованная структура (MixedPacked):\n";
    std::cout << "  sizeof(MixedPacked)  = " << sizeof(MixedPacked) << " байт\n";
    std::cout << "  alignof(MixedPacked) = " << alignof(MixedPacked) << " байт\n";
    std::cout << "  Смещения полей:\n";
    std::cout << "    a (char)   : " << offsetof(MixedPacked, a) << "\n";
    std::cout << "    b (int)    : " << offsetof(MixedPacked, b) << "\n";
    std::cout << "    c (char)   : " << offsetof(MixedPacked, c) << "\n";
    std::cout << "    d (double) : " << offsetof(MixedPacked, d) << "\n";
    std::cout << "    e (short)  : " << offsetof(MixedPacked, e) << "\n\n";

    MixedPacked packed_obj{'A', 42, 'B', 3.14, 7};
    int* ptr_b = &packed_obj.b;
    std::cout << "Адрес поля packed_obj.b: " << static_cast<const void*>(ptr_b)
              << " (кратен 4: "
              << ((reinterpret_cast<std::uintptr_t>(ptr_b) % alignof(int)) == 0 ? "да" : "нет")
              << ")\n";

    #ifdef DEMO_BIND_REF
        int& ref_b = packed_obj.b;
        (void)ref_b;
    #endif

    return 0;
}