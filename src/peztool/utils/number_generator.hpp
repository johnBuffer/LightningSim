#pragma once
#include <random>

namespace pez
{

class NumberGenerator
{
protected:
    std::mt19937 gen;

    NumberGenerator()
        : gen(0)
    {}

public:
    void setSeed(uint32_t const seed)
    {
        gen = std::mt19937{seed};
    }
};


template<typename T>
class RealNumberGenerator : public NumberGenerator
{
private:
    std::uniform_real_distribution<T> m_dis;

public:
    RealNumberGenerator()
        : m_dis(0.0f, 1.0f)
    {}

    // random_device is not copyable
    RealNumberGenerator(const RealNumberGenerator& right)
        : m_dis(right.m_dis)
    {}

    float get()
    {
        return m_dis(gen);
    }

    float getUnder(T max)
    {
        return get() * max;
    }

    float getRange(T min, T max)
    {
        return min + get() * (max - min);
    }

    float getRange(T width)
    {
        return getRange(-width, width) * 0.5f;
    }

    bool proba(float const p)
    {
        return get() < p;
    }
};


template<typename T, typename Tag>
class RNG
{
private:
    static RealNumberGenerator<T> gen;

public:
    static T get()
    {
        return gen.get();
    }

    static float getUnder(T max)
    {
        return gen.getUnder(max);
    }

    static uint64_t getUintUnder(uint64_t const max)
    {
        return static_cast<uint64_t>(gen.getUnder(static_cast<float>(max)));
    }

    static float getRange(T min, T max)
    {
        return gen.getRange(min, max);
    }

    static float getRange(T width)
    {
        return gen.getRange(width);
    }

    static float getFullRange(T width)
    {
        return gen.getRange(static_cast<T>(2.0f) * width);
    }

    static bool proba(float threshold)
    {
        return get() < threshold;
    }

    static void setSeed(uint32_t seed)
    {
        gen.setSeed(seed);
    }
};

template<typename T, typename Tag>
RealNumberGenerator<T> RNG<T, Tag>::gen = RealNumberGenerator<T>();

}

namespace viewer
{
struct RngTag {};
using RNGf = pez::RNG<float, RngTag>;
}
