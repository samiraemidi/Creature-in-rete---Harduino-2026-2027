#pragma once
#include <stdint.h>

namespace creature_lab {

enum class State : uint8_t {
    Sveglio, GiocoFisico, Storm, Dorme, Annoiato, Spaventato, Malato, Morto, Unisono, Nessuno, Nascita
};
enum class StormMode : uint8_t { Espansivo, Intrusivo };
enum class Visual : uint8_t {
    Sveglio, GiocoFisico, StormEspansivo, StormIntrusivo, Dorme,
    Annoiato, Spaventato, Malato, Morto, Unisono, Nascita, Affamato, Cooldown, Traccia, AttesaSoffio, Gonfiaggio
};

constexpr uint32_t illnessDurationMs=3600000;

constexpr int hatchTouches=3;
// Nasce al 20% della quantità: 20 punti, 60 pallini. La soglia di Malato sta più in basso,
// così ha circa 10 minuti per mangiare prima di ammalarsi. Prima erano 80 e 20.
constexpr int birthFood=20, sickFood=10;

struct Input {
    int energia = 100;
    int umore = 60;
    int nutrimento = birthFood;
    bool pastoCompleto=false, mangia=false;
    bool ritmoCompletato = false;
    bool ritmoScaduto = false;
    bool gioco = false;       // Impulso
    bool scossaForte = false; // Impulso
    bool coperto = false;    // Livello
    bool premuto = false;    // Livello
    bool soffio = false;
    float soffioMs = 0;
    bool shaken=false; // Scossa forte: da Morto fa tornare l'uovo
    bool eggTap = false, carezza=false, wake=false, tired=false;
    static constexpr uint32_t stormMs = 16000;
    static constexpr uint32_t durataIncontroLocale=8000;
    uint32_t incontroMs = durataIncontroLocale;
    // UNISONO COMUNE: livello, vero finché la radio è in una sessione. Porta in Unisono
    // da qualsiasi stato e senza condizioni; quando torna falso si riprende da dov'era.
    bool radioUnisono=false;
    int bpm=90;
    bool richiamoStorm=false, trattieniStorm=false;
    uint32_t tempoSessioneMs=0;
    uint32_t cooldownIncontroMs = 240000;
    int sogliaEnergiaGioco = 30;
    int sogliaEnergiaUnisono = 80;
    StormMode storm = StormMode::Espansivo;
    bool provaLocale=false;
    bool forzaStato = false;  // Impulso: comando seriale "stato ..."
    State statoForzato = State::Sveglio;
};

struct Config {
    uint32_t nascitaMs = 2000;
    uint32_t cooldownMs = 3000;
    uint32_t tracciaMs = 15000;
    int fameSotto = 35;
};

struct Effects {
    int deltaUmore = 0;
    bool rinato = false;
    float nutrimentoSoffioMs = 0;
};

struct Frame {
    Visual visual;
    uint32_t elapsedMs;
};

class Core {
public:
    explicit Core(Config config = {}) : config_(config) {}

    void reset(uint32_t now, uint32_t generation = 1) {
        *this = Core(config_);
        generation_ = generation;
        entered_ = now;
        birthAt_ = now;
    }

    State state() const { return state_; }
    uint32_t stateAge(uint32_t now) const {return now-entered_;}
    void resume(uint32_t now,State state,uint32_t generation,uint32_t age,int taps,
                int calm,uint32_t cooldown,uint32_t duration){
      reset(now,generation);
      enter(state,now-age);
      birth_=false;
      cracks_=state==State::Nessuno?0:state==State::Nascita?taps:hatchTouches;
      crackAt_=now-(state==State::Nascita?age:hatchMs);
      if(state==State::Spaventato){
        soothed_=calm;
        for(int i=0;i<calm;++i)strokes_[i]=now-5000;
      }
      incontroCooldown_=cooldown>0;
      incontroTerminato_=now-(duration-cooldown);
    }
    uint32_t generation() const { return generation_; }
    static constexpr int calmGroups=3;
    int soothed() const {return soothed_;}
    uint32_t strokeAt(int group) const {return strokes_[group];}
    int cracks() const { return cracks_; }
    uint32_t lastCrack() const { return crackAt_; }
    static constexpr uint32_t hatchMs=8000;
    uint32_t incontroRestante(uint32_t now,uint32_t duration) const {
        const uint32_t age=now-incontroTerminato_;
        return incontroCooldown_&&age<duration?duration-age:0;
    }
    int ingressoUnisono() const { return ingressoUnisono_; }
    // Stato ed età conservati durante la sessione radio (servono anche al salvataggio).
    bool sospesa() const {return radio_;}
    State statoSospeso() const {return viva_.state;}
    uint32_t etaSospesa() const {return viva_.age;}
    uint32_t sospesaDa(uint32_t now) const {return radio_?now-radioAt_:0;}

    Effects update(uint32_t now, const Input& in) {
        Effects effects;
        if(in.forzaStato){force(in.statoForzato,now,in);return effects;}
        // UNISONO COMUNE, regole 1, 2, 6 e 7: qui comanda solo la radio. Uovo, Dorme, Malato,
        // Spaventato e Morto compresi. Energia e pausa valgono per proporre, mai per accettare.
        if(in.radioUnisono){
            if(!radio_){
                radio_=true;radioAt_=now;
                if(state_!=State::Unisono){
                    const bool interno=state_==State::Storm&&in.richiamoStorm;
                    viva_=interno?History{State::Sveglio,0}:History{state_,now-entered_};
                    ingressoUnisono_=interno?1:2;
                    state_=State::Unisono;
                }
            }
            entered_=now-in.tempoSessioneMs;
            return effects;
        }
        if(radio_){
            // Il tempo della sessione non conta per la vita: schiusa, malattia e calma riprendono.
            radio_=false;
            crackAt_+=now-radioAt_;
            state_=viva_.state;entered_=now-viva_.age;
            incontroTerminato_=now;incontroCooldown_=true;
            trace_=false;traceAt_=now;
            return effects;
        }
        const uint32_t age = now - entered_;
        if (state_ == State::Morto) {
            if (in.shaken) {
                reset(now, generation_ + 1);
                effects.rinato = true;
            }
            return effects;
        }

        if (state_ == State::Nessuno || state_ == State::Nascita) {
            if(in.eggTap && cracks_<hatchTouches){ // Solo i tocchi fanno nascere
                if(!cracks_)enter(State::Nascita,now);
                ++cracks_; crackAt_=now;
            }
            if(cracks_==hatchTouches && now-crackAt_>=hatchMs){
                birthAt_=now;
                enter(State::Sveglio,now);
            }
            return effects;
        }


        if (state_==State::Malato && age>=illnessDurationMs){
            enter(State::Morto,now);return effects;
        }
        if (state_ == State::Unisono) {
            if (age >= in.incontroMs) {
                enter(viva_.state, now - viva_.age);
                if(!in.provaLocale){incontroTerminato_=now;incontroCooldown_=true;}
                trace_ = false;
                traceAt_ = now;
            }
            return effects;
        }

        if(state_==State::Storm && in.scossaForte){
            saveHealthy(now); enter(State::Spaventato,now); return effects;
        }
        if(in.nutrimento<=sickFood && state_!=State::Malato && state_!=State::Storm){
            enter(State::Malato,now);
            return effects;
        }
        if(!in.coperto)ignoreCover_=false;
        if (((in.coperto&&!ignoreCover_)||in.tired) && (state_==State::Sveglio||state_==State::Annoiato||state_==State::GiocoFisico)){
            enter(State::Dorme,now);return effects;
        }
        if (healthy(state_) && state_!=State::Dorme) {
            if (in.scossaForte) {
                saveHealthy(now);
                enter(State::Spaventato, now);
                return effects;
            }
        }

        switch (state_) {
        case State::Sveglio:
        case State::Annoiato:
            if (in.gioco && in.energia > in.sogliaEnergiaGioco) enter(State::GiocoFisico, now);
            else if(state_==State::Sveglio && in.umore<20)enter(State::Annoiato,now);
            else if(state_==State::Annoiato && in.umore>=20)enter(State::Sveglio,now);
            break;
        case State::GiocoFisico:
            if (in.ritmoCompletato) {
                storm_ = in.storm;
                enter(State::Storm, now);
            } else if (in.ritmoScaduto) {
                enter(State::Sveglio, now);
            }
            break;
        case State::Storm:
            if (!in.trattieniStorm&&age >= in.stormMs) enter(State::Sveglio, now);
            break;
        case State::Dorme:
            if(in.scossaForte){ignoreCover_=in.coperto; enter(State::Spaventato,now);}
            else if (in.wake||(in.energia>=100&&age>=10000)){
                ignoreCover_=in.coperto; enter(State::Sveglio, now);
            }
            break;
        case State::Spaventato:
            if(in.carezza){
                strokes_[soothed_++]=now;
                if(soothed_==calmGroups)enter(State::Sveglio,now);
            }
            break;
        case State::Malato:
            if(in.pastoCompleto && in.nutrimento>sickFood){
                enter(State::Sveglio,now);
            }
            break;
        default:
            break;
        }
        return effects;
    }

    Frame frame(uint32_t now, int nutrimento) {
        const uint32_t age = now - entered_;
        if (birth_ && now - birthAt_ >= config_.nascitaMs) birth_ = false;
        if (cooldown_ && now - cooldownAt_ >= config_.cooldownMs) cooldown_ = false;
        if (trace_ && now - traceAt_ >= config_.tracciaMs) trace_ = false;

        switch (state_) {
        case State::Sveglio:
            if (birth_) return {Visual::Nascita, now - birthAt_};
            if (nutrimento >= 20 && nutrimento < config_.fameSotto) return {Visual::Affamato, age};
            if (cooldown_) return {Visual::Cooldown, now - cooldownAt_};
            if (trace_) return {Visual::Traccia, age};
            return {Visual::Sveglio, age};
        case State::GiocoFisico: return {Visual::GiocoFisico, age};
        case State::Storm:
            return {storm_ == StormMode::Espansivo ? Visual::StormEspansivo : Visual::StormIntrusivo, age};
        case State::Dorme: return {Visual::Dorme, age};
        case State::Annoiato: return {Visual::Annoiato, age};
        case State::Spaventato: return {Visual::Spaventato, age};
        case State::Malato: return {Visual::Malato, age};
        case State::Morto: return {Visual::Morto, age};
        case State::Unisono: return {Visual::Unisono, age};
        case State::Nessuno: return {Visual::AttesaSoffio, age};
        case State::Nascita: return {Visual::Gonfiaggio, age};
        }
        return {Visual::Sveglio, age};
    }

private:
    struct History { State state; uint32_t age; };

    static bool healthy(State state) {
        return state == State::Sveglio || state == State::Annoiato ||
               state == State::GiocoFisico || state == State::Storm || state == State::Dorme;
    }

    void saveHealthy(uint32_t now) {
        healthy_ = {state_, now - entered_};
    }

    // Salta direttamente a uno stato (debug da seriale), saltando le condizioni d'ingresso.
    void force(State state, uint32_t now, const Input& in) {
        radio_=false;
        if(state==State::Nessuno||state==State::Nascita){reset(now,generation_);return;}
        if(cracks_<hatchTouches){cracks_=hatchTouches;crackAt_=now-hatchMs;birthAt_=now;}
        if(healthy(state_))saveHealthy(now);
        if(state==State::Unisono){
            viva_=healthy(state_)?History{state_,now-entered_}:History{State::Sveglio,0};
            ingressoUnisono_=2;
        }
        if(state==State::Storm)storm_=in.storm;
        ignoreCover_=in.coperto;
        enter(state,now);
    }

    void enter(State state, uint32_t at) {
        if(state==State::Spaventato)soothed_=0;
        state_ = state;
        entered_ = at;
    }



    Config config_;
    State state_ = State::Nessuno;
    int soothed_=0;
    uint32_t strokes_[calmGroups]{};
    int cracks_=0;
    uint32_t crackAt_=0;
    StormMode storm_ = StormMode::Espansivo;
    History healthy_{State::Sveglio, 0};
    History viva_{State::Sveglio, 0};
    uint32_t generation_ = 1;
    uint32_t entered_ = 0;
    uint32_t birthAt_ = 0;
    uint32_t cooldownAt_ = 0;
    uint32_t traceAt_ = 0;
    uint32_t incontroTerminato_ = 0;
    bool incontroCooldown_ = false;
    int ingressoUnisono_ = 0;
    bool radio_ = false;
    uint32_t radioAt_ = 0;
    bool ignoreCover_=false;
    bool birth_ = true;
    bool cooldown_ = false;
    bool trace_ = false;
};

constexpr int Width = 320;
constexpr int Height = 240;
constexpr int CenterX = Width / 2;
constexpr int CenterY = Height / 2;

struct Rgb { uint8_t r, g, b; };

inline uint16_t rgb565(Rgb c) {
    return uint16_t(((c.r & 248u) << 8) | ((c.g & 252u) << 3) | (c.b >> 3));
}

namespace detail {
constexpr float Tau = 6.283185307f;
constexpr Rgb Blue{150,207,245}, Violet{24,110,251}, Pink{236,112,245};
constexpr Rgb Amber{255,132,53}, Yellow{255,226,92};
constexpr Rgb Rose=Amber, Red{255,42,58}, White{252,252,252};

inline float fract(float x) { return x - int(x); } // Argomenti non negativi.
// Sul CoreS3 divisione e radice sono funzioni in ROM, lunghe centinaia di cicli: nei cicli
// dei pallini erano la causa principale degli scatti. Il processore ha però una stima
// immediata, che due o tre correzioni portano alla precisione normale. Solo per v > 0.
inline float inverse(float v) {
#if defined(__XTENSA__)
    float y;
    __asm__("recip0.s %0, %1" : "=f"(y) : "f"(v));
    for (int k = 0; k < 3; ++k) {
        float e = 1;
        __asm__("msub.s %0, %1, %2" : "+f"(e) : "f"(v), "f"(y));
        __asm__("madd.s %0, %1, %2" : "+f"(y) : "f"(y), "f"(e));
    }
    return y;
#else
    return 1 / v;
#endif
}
inline float root(float v) {
#if defined(__XTENSA__)
    float y;
    if (v < 1e-12f) return 0;
    __asm__("rsqrt0.s %0, %1" : "=f"(y) : "f"(v));
    for (int k = 0; k < 3; ++k) y += .5f * y * (1 - v * y * y);
    return v * y;
#else
    return __builtin_sqrtf(v);
#endif
}
#if defined(__XTENSA__)
__attribute__((always_inline))
#endif
inline float wave(float angle) {
    // Approssimazione periodica del seno, senza dipendenze da libm.
    float turns = angle * (1.f / Tau); // evita la divisione nel percorso caldo su S3
    float x = turns - int(turns);
    if (x < 0) x += 1;
    if (x > 0.5f) x -= 1;
    const float y = 8 * x * (1 - 2 * (x < 0 ? -x : x));
    return y + 0.225f * y * ((y < 0 ? -y : y) - 1);
}
inline Rgb dim(Rgb c, float factor) {
    return {uint8_t(c.r * factor), uint8_t(c.g * factor), uint8_t(c.b * factor)};
}
inline int roundPixel(float v) { return int(v + (v < 0 ? -0.5f : 0.5f)); }

template<class Sink>
void dot(Sink& out, float x, float y, float size, Rgb color) {
    out.disc(CenterX + roundPixel(x), CenterY + roundPixel(y), roundPixel(size), color);
}

template<class Sink>
void polar(Sink& out, float radius, float angle, float size, Rgb color) {
    dot(out, radius * wave(angle + Tau / 4), radius * wave(angle), size, color);
}

template<class Sink>
void ring(Sink& out, int n, float radius, float angle, float size, Rgb color) {
    for (int i = 0; i < n; ++i) polar(out, radius, angle + Tau * i / n, size, color);
}
} // namespace detail

// Sink: clear(Rgb), disc(int x, int y, int radius, Rgb), con clipping a 320x240.
template<class Sink>
void render(Sink& out, Frame frame) {
    using namespace detail;
    const float t = (frame.elapsedMs % 300000u) * 0.001f;
    out.clear({0, 0, 0});

    switch (frame.visual) {
    case Visual::AttesaSoffio:
    case Visual::Gonfiaggio:
        break;
    case Visual::Sveglio:
    case Visual::Dorme:
    case Visual::Cooldown:
    case Visual::Traccia: {
        const bool asleep = frame.visual == Visual::Dorme;
        const bool cooling = frame.visual == Visual::Cooldown;
        const float pulse = wave(Tau * t * (asleep ? 0.2f : 0.7f));
        const float light = asleep ? 0.26f + 0.05f * pulse : cooling ? 0.52f : 1.0f;
        const float r = (asleep ? 43 : 64) + 3 * pulse;
        ring(out, 36, r + 16, 0, 1, dim(Blue, light * 0.25f));
        for (int i = 0; i < (asleep ? 8 : 12); ++i) {
            polar(out, r, Tau * i / (asleep ? 8 : 12), 6 + pulse,
                  dim(Blue, light));
        }
        dot(out, 0, 0, asleep ? 4 : 10, dim(Blue, light));
        if (!asleep) dot(out, 0, 0, 4, dim(Blue, light));
        if (cooling) ring(out, 9, 75 + 12 * fract(t * 0.8f), t, 1, dim(Pink, 0.5f));
        if (frame.visual == Visual::Traccia) {
            for (int i = 0; i < 30; ++i) {
                const float a = i * 0.43f;
                const float s = i * 0.32f;
                dot(out, s * wave(a + Tau / 4), -r + s * wave(a), 1, Pink);
            }
        }
        break;
    }
    case Visual::GiocoFisico: {
        const float call = wave(Tau * 1.6f * t);
        ring(out, 8, 38 + 5 * call, 0.2f, 5 + call, Rose);
        ring(out, 8, 72 - 7 * call, 0.39f, 7 - 2 * call, Pink);
        ring(out, 32, 40 + 36 * fract(t * 1.6f), 0.1f, 1.5f, Violet);
        dot(out, 0, 0, 11 + 2 * call, White);
        dot(out, 0, 0, 5, Rose);
        break;
    }
    case Visual::StormEspansivo:
        for (int i = 0; i < 7; ++i) {
            const float p = fract(i / 7.0f + t * 0.55f);
            ring(out, 12 + 3 * i, 16 + 90 * p, i * 0.19f + t * 0.23f,
                 5.6f - 4.6f * p, dim(p < 0.46f ? Red : Pink, 1 - 0.72f * p));
        }
        dot(out, 0, 0, 10, White);
        dot(out, 0, 0, 6, Red);
        break;
    case Visual::StormIntrusivo:
        {
        const float fold=fract(t*.30f);
        const float reach=fold<.55f?1-.70f*fold/.55f:.30f+.70f*(fold-.55f)/.45f;
        ring(out, 48, 97*reach, 0, 1, dim(Blue, 0.56f));
        for (int arm = 0; arm < 10; ++arm) {
            for (int i = 0; i < 11; ++i) {
                const float p = fract(i / 11.0f + 1 - fract(t * 0.62f));
                polar(out, (8 + 82 * p)*reach, arm * Tau / 10 + 1.6f * p + t * 0.35f,
                      3.8f - 2.3f * p, p < 0.45f ? Pink : Violet);
            }
        }
        dot(out, 0, 0, 8, White);
        dot(out, 0, 0, 4, Pink);
        break;
        }
    case Visual::Spaventato:
    case Visual::Annoiato: {
        const bool scared = frame.visual == Visual::Spaventato;
        const float step = scared ? t * 1.8f : t * 0.27f;
        for (int i = 0; i < 6; ++i) {
            const float a = Tau * i / 6 + 0.35f;
            const float phase = fract(step + i * 0.147f);
            const float r = 35 + phase * 56;
            const Rgb color = scared ? (i % 2 ? Amber : Yellow) : dim(i % 2 ? Blue : Violet, 0.58f);
            for (int echo = 3; echo >= 0; --echo) {
                const float x = scared ? (r - 5 * echo) * wave(a + Tau / 4)
                                       : (i % 3 - 1) * 50 + 40 * phase - 5 * echo;
                const float y = scared ? (r - 5 * echo) * wave(a)
                                       : (i / 3 ? 31 : -57) + 42 * phase - 4 * echo;
                dot(out, x, y, 5 - echo, dim(color, (1 - 0.22f * echo) * (1 - 0.4f * phase)));
            }
        }
        ring(out, 14, 77, t * 0.2f, 1, dim(scared ? Rose : Violet, 0.36f));
        break;
    }
    case Visual::Malato:
        for (int i = 0; i < 10; ++i) {
            const float a = Tau * i / 10;
            const float tremor = wave(23 * t + i * 2.3f);
            const float r = 59 + 4 * tremor;
            const Rgb color = i % 3 ? Rose : Red;
            polar(out, r + 4, a + 0.08f, 7, dim(color, 0.24f));
            polar(out, r, a, 6, dim(color, 0.43f + 0.20f * tremor));
        }
        dot(out, 0, 0, 5, dim(Red, 0.24f));
        break;
    case Visual::Morto:
        ring(out, 48, 65, 0, 1, {36, 36, 36});
        dot(out, 0, 0, 3, {42, 42, 42});
        break;
    case Visual::Unisono: {
        const Rgb colors[] = {Blue, Violet, Pink, Amber, Red, Yellow, White};
        for (int row = 0; row < 9; ++row) {
            for (int col = 0; col < 11; ++col) {
                const int cell=row*11+col;
                const float drift=wave(t*2.3f+cell*.79f);
                const float x=(col-5)*34+((row%2)*14)+5*drift;
                const float y=(row-4)*33+5*wave(t*1.8f+cell*.58f);
                dot(out,x,y,29+3*drift,colors[(cell*11+row*row+col*col)%7]);
            }
        }
        for (int layer = 0; layer < 2; ++layer) {
            for (int arm = 0; arm < 7; ++arm) {
                for (int i = 22; i >= 0; --i) {
                    const float p = fract(i / 23.0f + t * (layer ? 0.24f : 0.31f));
                    const float r = 195 * p;
                    const float a = Tau * arm / 7 + (layer ? -1.8f : 2.2f) * p + t * 0.7f;
                    const float size = layer ? 2 + 7 * p : 5 + 27 * p;
                    polar(out, r, a, size, colors[(arm + i / 5 + layer * 2) % 7]);
                }
            }
        }
        break;
    }
    case Visual::Nascita:
        for (int i = 0; i < 3; ++i) {
            const float p = fract(i / 3.0f + t * 0.8f);
            ring(out, 52, 18 + 59 * p, t * 0.25f, 1, dim(Yellow, 0.58f - 0.5f * p));
        }
        dot(out, 0, 0, 11 + 2 * wave(Tau * t), Yellow);
        break;
    case Visual::Affamato:
        ring(out, 36, 62, 0, 1, dim(Rose, 0.27f));
        ring(out, 6, 21 + 2 * wave(Tau * 0.5f * t), 0.15f, 4, Rose);
        dot(out, 0, 0, 7, Red);
        dot(out, 0, 0, 2, Rose);
        break;
    }
}

} // namespace creature_lab
