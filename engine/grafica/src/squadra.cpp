#include "grafica/squadra.hpp"

#include <utility>

namespace officina {

Squadra::Squadra(int quanti) {
    for (int i = 1; i < quanti; ++i) fili_.emplace_back([this] { lavora(); });
}

Squadra::~Squadra() {
    {
        const std::lock_guard<std::mutex> l(m_);
        fine_ = true;
    }
    via_.notify_all();
    for (std::thread& t : fili_) t.join();
}

void Squadra::prendi(unsigned giro, int n, const std::function<void(int)>& f) {
    for (std::uint64_t s = stato_.load();;) {
        if (static_cast<unsigned>(s >> 32) != giro || static_cast<int>(s & 0xffffffffu) >= n) return;
        if (!stato_.compare_exchange_weak(s, s + 1)) continue;
        try {
            f(static_cast<int>(s & 0xffffffffu));             // f resta valida: questo giro non finisce senza questo pezzo
        } catch (...) {
            const std::lock_guard<std::mutex> l(m_);
            if (!guaio_) guaio_ = std::current_exception();
        }
        if (fatti_.fetch_add(1) + 1 == n) {
            const std::lock_guard<std::mutex> l(m_);
            fatto_.notify_one();
        }
        s = stato_.load();
    }
}

void Squadra::lavora() {
    unsigned visto = 0;
    for (;;) {
        const std::function<void(int)>* f;
        int n;
        {
            std::unique_lock<std::mutex> l(m_);
            via_.wait(l, [&] { return fine_ || giro_ != visto; });
            if (fine_) return;
            visto = giro_, f = f_, n = n_;
        }
        prendi(visto, n, *f);
    }
}

void Squadra::dividi(int n, const std::function<void(int)>& f) {
    if (n <= 0) return;
    {
        const std::lock_guard<std::mutex> l(m_);
        f_ = &f, n_ = n, fatti_ = 0;
        stato_ = static_cast<std::uint64_t>(++giro_) << 32;
    }
    via_.notify_all();
    prendi(giro_, n, f);
    std::unique_lock<std::mutex> l(m_);
    fatto_.wait(l, [&] { return fatti_ == n; });
    if (guaio_) std::rethrow_exception(std::exchange(guaio_, nullptr));
}

}  // namespace officina
