#pragma once
namespace digit {
// Ordinary reference, Apple M1. These checks deliberately require exact bytes.
// Inputs are generated locally. No archive, model, or external answer file is read.
inline Data generated() {
    Data d{string(fitRows * area, 0), string(fitRows, 0)};
    for (int r = 0; r < fitRows; ++r) {
        d.labels[r] = char((r * 7 + r / 19) % 10);
        for (int p = 0; p < area; ++p)
            d.images[r * area + p] =
                char((37*r + 53*p + (p+1)*(r%127) + (p/28)*(p%28)) & 255);
    }
    return d;
}

template<class T> void add(string &s, const T *ptr, size_t n = 1) {
    s.append(reinterpret_cast<const char *>(ptr), n * sizeof(T));
}
inline void selfTest() {
    static constexpr const char *answers[] = {
        "7af721211b80934aac68f27f4083ffe7d930d01b6d7fef8802c1f662e1736141", // init
        "e051553b54b9411d620a33cd08461576dc2987eca82824b2efe9062e5fa1bcce", // clocks
        "0b4c63391957e427428385f627a343bc00d6dd468d124c111abae8627100b1e1", // draws
        "c7e2ae1eec09ec4c3f7d98615b3dc5895e59e6d3e08410701a439094515477ee", // pixels
        "74eac8ed969ad2f4e44eec3744302c4e670d99badc44e48f00de57df4025a6c2", // step
        "7c1c2df1208dcd1c8e7cf0cf6a39439fb6e77a28aa920333ed35ed7eb8d615e9", // ema
        "404580b57e1399ebd40f6ad975657aa6325ccbffd27db9d97fa73b00d13be384", // draws
        "709981f39d9b565af31b0cd9fbac5755ce2970a8ebf4656214de09904e7a5c9e", // pixels
        "1a8a1a443b120ccda68ebd45898a68385ba114d4a6a888a5874a3028c5066512", // step
        "d1a5d79a00ee4b122388d9527cb7f72022008a967c2f9294060e36d728cb12a4", // ema
        "303290c450fa28fe41725a2243ce3d3d14a94a6685fb4f935bfa67ac084683b9", // draws
        "36adbcf655cb7913bc7d36f615d5ab3ce3734f208760ce84600b5cfc52359b6d", // pixels
        "1fdd3159be2905c0f86e6985cdc44d162dc3661f698e16464f6243918acc2976", // step
        "84d7d39714a6145b5c11f4c3acfc726de249c962b67f6429f0085b02f54693b4", // ema
        "c01764ee7e93597400843061c046531f7b2340f98f9bd4199bcf2affc2332905", // tail
    };
    unsigned cursor = 0;
    auto check = [&](const char *name, const string &payload) {
        string digest = sha(payload);
        std::cout << name << " " << digest << "\n";
        if (cursor >= std::size(answers) || digest != answers[cursor++])
            throw std::runtime_error(string("Ordinary reference exact parity unavailable at ") + name);
    };
    Trainer t(Recipe(4400101));
    check("init", packet(t.recipe, t.state.master));
    need(t.state.ema == t.state.master, "EMA initialization");
    string clocks;
    for (int i = 0; i < Recipe::steps; ++i) {
        Cycle clock(i, Recipe::steps);
        add(clocks, &clock.rate);
        add(clocks, &clock.beta);
    }
    check("clocks", clocks);
    Data d = generated();
    for (int step = 0; step < 3; ++step) {
        const double loss = t.advance(d);
        string draws;
        add(draws, t.ids.data(), t.ids.size());
        add(draws, &t.sampler.stream);
        add(draws, t.targets.data(), t.targets.size());
        check("draws", draws);
        string pixels;
        add(pixels, t.pixels.data(), t.pixels.size());
        check("pixels", pixels);
        string stepState;
        add(stepState, &loss);
        for (auto p : {&t.engine.g, &t.state.master, &t.state.m, &t.state.v, &t.state.ema})
            add(stepState, p->data(), p->size());
        check("step", stepState);
        check("ema", packet(t.recipe, t.state.ema));
    }
    // Evaluate only the first 17 examples of the next manufactured batch.
    t.prepare(d);
    t.engine.load(t.state.ema);
    constexpr int n = 17;
    const double loss = t.engine.batch(t.state.ema, t.pixels.data(), t.targets.data(), n, false);
    string tail;
    add(tail, &loss);
    add(tail, t.engine.y.data(), 10*n);
    add(tail, t.engine.pred.data(), n);
    add(tail, t.engine.bits.data(), n);
    check("tail", tail);
    need(cursor == std::size(answers) && t.state.step == 3, "incomplete self-test");
    std::cout << "PASS synthetic ordinary 511, three updates and 17 EMA predictions\n";
}
} // namespace digit
