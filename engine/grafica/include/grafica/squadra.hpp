#pragma once
// Una squadra fissa di fili di lavoro: si creano una volta e si svegliano a ogni immagine, senza i picchi di chi li ricrea.
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <exception>
#include <functional>
#include <mutex>
#include <thread>
#include <vector>

namespace officina {

class Squadra {
public:
    explicit Squadra(int quanti);
    ~Squadra();
    Squadra(const Squadra&) = delete;
    Squadra& operator=(const Squadra&) = delete;
    int quanti() const { return static_cast<int>(fili_.size()) + 1; }
    // Chiama f(k) per ogni k da 0 a n-1, dividendo il lavoro; torna quando è tutto finito. Se un pezzo lancia un'eccezione
    // gli altri finiscono lo stesso, e la prima arriva a chi ha chiamato
    void dividi(int n, const std::function<void(int)>& f);

private:
    void lavora();
    void prendi(unsigned giro, int n, const std::function<void(int)>& f);
    std::vector<std::thread> fili_;
    std::mutex m_;
    std::condition_variable via_, fatto_;
    // Giro e prossimo pezzo stanno nello stesso numero: chi si sveglia tardi non trova lavoro e non fa aspettare nessuno
    std::atomic<std::uint64_t> stato_{0};
    std::atomic<int> fatti_{0};
    const std::function<void(int)>* f_ = nullptr;
    int n_ = 0;
    unsigned giro_ = 0;
    std::exception_ptr guaio_;                              // protetto da m_
    bool fine_ = false;
};

}  // namespace officina
