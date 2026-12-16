// W12 reminder queue: the C++ module of the kernel, exposed to the C shell
// through an extern "C" surface.
#include "../remind.h"

#include "vga.h"

namespace w12 {

class ReminderQueue {
public:
    static constexpr int Capacity = 16;

    void add(const char *text)
    {
        if (count_ >= Capacity)
            return;
        char *dst = items_[count_];
        int i = 0;
        while (text[i] && i < MaxLen - 1) {
            dst[i] = text[i];
            i++;
        }
        dst[i] = '\0';
        count_++;
    }

    void list() const
    {
        if (count_ == 0) {
            vga_write_line("no reminders");
            return;
        }
        for (int i = 0; i < count_; i++) {
            vga_write_dec(i + 1);
            vga_write(". ");
            vga_write_line(items_[i]);
        }
    }

private:
    static constexpr int MaxLen = 80;
    char items_[Capacity][MaxLen] = {};
    int count_ = 0;
};

ReminderQueue g_reminders;

}

void reminders_add(const char *text)
{
    w12::g_reminders.add(text);
}

void reminders_list(void)
{
    w12::g_reminders.list();
}
