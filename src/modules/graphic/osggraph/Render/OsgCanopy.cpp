/***************************************************************************
    OsgCanopy.cpp -- how much the plants hide the sky, at each point of the track
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

#include <osg/Array>
#include <osg/Geode>
#include <osg/Geometry>
#include <osg/NodeVisitor>
#include <osg/Texture2D>
#include <osg/TriangleIndexFunctor>
#include <osgDB/FileNameUtils>

#include <tgf.h>

#include "OsgCanopy.h"

namespace osggraph {

namespace {

const float Side = 2.0f;       // m, of a cube
const float Full = 0.55f;      // part of a leaf image that is not a hole (estimate)
const float Spread = 0.35f;    // leaves turned every way hide half of their area, and a third less as they come in bunches
const int Row = 8;             // cubes along a block

struct Block
{
    int x, y, z;                            // in blocks
    float leaves[Row * Row * Row];          // m2
    bool wanted[Row * Row * Row];
    osg::Vec4ub sky[Row * Row * Row];       // open side, hidden part
};

int at(float v)
{
    return (int)floorf(v / Side);
}

int inBlock(int x, int y, int z)
{
    return ((z & (Row - 1)) * Row + (y & (Row - 1))) * Row + (x & (Row - 1));
}

osg::Vec4ub packed(const osg::Vec4f &s)
{
    unsigned char c[4];

    for (int i = 0; i < 4; i++)
        c[i] = (unsigned char)(255.0f * std::max(0.0f, std::min(1.0f, i < 3 ? 0.5f + 0.5f * s[i] : s[i])) + 0.5f);
    return osg::Vec4ub(c[0], c[1], c[2], c[3]);
}

struct Part
{
    osg::ref_ptr<osg::Geometry> geometry;
    osg::Matrix place;
    bool leaves, grass;
};

struct Corners
{
    std::vector<unsigned> list;

    void operator()(unsigned a, unsigned b, unsigned c)
    {
        list.push_back(a);
        list.push_back(b);
        list.push_back(c);
    }
};

class Collect : public osg::NodeVisitor
{
public:
    std::vector<Part> parts;

    Collect() : osg::NodeVisitor(TRAVERSE_ALL_CHILDREN) {}

    void apply(osg::Geode &geode) override
    {
        const osg::Matrix place = osg::computeLocalToWorld(getNodePath());

        for (unsigned i = 0; i < geode.getNumDrawables(); i++)
        {
            osg::Geometry *g = geode.getDrawable(i)->asGeometry();
            const osg::Vec3Array *v = g ? dynamic_cast<const osg::Vec3Array *>(g->getVertexArray()) : NULL;

            if (!v || v->empty())
                continue;

            Part p;

            p.geometry = g;
            p.place = place;
            p.leaves = p.grass = false;
            look(geode.getStateSet(), p);
            look(g->getStateSet(), p);
            parts.push_back(p);
        }
    }

private:
    static bool has(const std::string &name, std::initializer_list<const char *> words)
    {
        for (const char *w : words)
            if (name.find(w) != std::string::npos)
                return true;
        return false;
    }

    static void look(const osg::StateSet *set, Part &p)
    {
        const osg::Texture2D *t = set ? dynamic_cast<const osg::Texture2D *>(set->getTextureAttribute(0, osg::StateAttribute::TEXTURE)) : NULL;

        if (!t || !t->getImage() || !(set->getAttribute(osg::StateAttribute::ALPHAFUNC) || (set->getMode(GL_BLEND) & osg::StateAttribute::ON)))
            return;

        std::string name = osgDB::getSimpleFileName(t->getImage()->getFileName());

        std::transform(name.begin(), name.end(), name.begin(), ::tolower);
        p.grass = has(name, { "herbe", "grass", "touffe" });
        // Fences, people and signs are cut out of an image too: only plants count
        p.leaves = !p.grass && has(name, { "arbre", "tree", "feuill", "leaf", "leave", "foliage", "haie", "hedge", "bush", "buisson", "shrub", "pin_", "pine", "foret", "forest", "bois", "branch", "rameau" });
    }
};

class Field
{
public:
    std::vector<std::unique_ptr<Block> > blocks;

    void add(const osg::Vec3 &a, const osg::Vec3 &b, const osg::Vec3 &c)
    {
        const osg::Vec3 u = b - a, v = c - a;
        const float area = 0.5f * (u ^ v).length();
        const int n = std::max(1, std::min(40, (int)ceilf(sqrtf(area) / (0.6f * Side))));

        for (int i = 0; i < n; i++)
            for (int j = 0; i + j < n; j++)
            {
                const osg::Vec3 p = a + u * ((i + 0.33f) / n) + v * ((j + 0.33f) / n);
                const int x = at(p.x()), y = at(p.y()), z = at(p.z());

                block(x, y, z).leaves[inBlock(x, y, z)] += area * Full * 2.0f / (n * (n + 1));
            }
    }

    // First tell where the sky is wanted, then measure() them all, then read
    void want(const osg::Vec3 &p)
    {
        const int x = at(p.x() - 0.5f * Side), y = at(p.y() - 0.5f * Side), z = at(p.z() - 0.5f * Side);

        for (int k = 0; k < 8; k++)
        {
            const int i = x + (k & 1), j = y + ((k >> 1) & 1), l = z + (k >> 2);

            block(i, j, l).wanted[inBlock(i, j, l)] = true;
        }
    }

    void measure()
    {
        const unsigned nb = std::max(1u, std::min(8u, std::thread::hardware_concurrency()));
        std::atomic<size_t> next(0);
        const auto work = [&]
        {
            size_t i;

            while ((i = next++) < blocks.size())
                for (int k = 0; k < Row * Row * Row; k++)
                    if (blocks[i]->wanted[k])
                        blocks[i]->sky[k] = centre(blocks[i]->x * Row + k % Row, blocks[i]->y * Row + k / Row % Row, blocks[i]->z * Row + k / (Row * Row));
        };
        std::vector<std::thread> others;

        for (unsigned i = 1; i < nb; i++)
            others.push_back(std::thread(work));
        work();
        for (std::thread &t : others)
            t.join();
    }

    osg::Vec4f sky(const osg::Vec3 &p)
    {
        const float x = p.x() / Side - 0.5f, y = p.y() / Side - 0.5f, z = p.z() / Side - 0.5f;
        const int ix = (int)floorf(x), iy = (int)floorf(y), iz = (int)floorf(z);
        osg::Vec4f sum;

        for (int k = 0; k < 8; k++)
        {
            const int i = k & 1, j = (k >> 1) & 1, l = k >> 2;
            const float w = (i ? x - ix : 1.0f - x + ix) * (j ? y - iy : 1.0f - y + iy) * (l ? z - iz : 1.0f - z + iz);
            const osg::Vec4ub &s = block(ix + i, iy + j, iz + l).sky[inBlock(ix + i, iy + j, iz + l)];

            sum += osg::Vec4f(s.r() / 127.5f - 1.0f, s.g() / 127.5f - 1.0f, s.b() / 127.5f - 1.0f, s.a() / 255.0f) * w;
        }
        return sum;
    }

private:
    std::unordered_map<uint64_t, Block *> known;
    uint64_t lastKey = ~0ull;
    Block *last = nullptr;

    static uint64_t key(int x, int y, int z)
    {
        return ((uint64_t)(uint32_t)((x >> 3) + (1 << 20)) << 42) | ((uint64_t)(uint32_t)((y >> 3) + (1 << 20)) << 21) | (uint32_t)((z >> 3) + (1 << 20));
    }

    Block &block(int x, int y, int z)
    {
        const uint64_t k = key(x, y, z);

        if (k != lastKey)
        {
            Block *&b = known[k];

            if (!b)
            {
                blocks.push_back(std::unique_ptr<Block>(new Block()));
                b = blocks.back().get();
                b->x = x >> 3;
                b->y = y >> 3;
                b->z = z >> 3;
            }
            last = b;
            lastKey = k;
        }
        return *last;
    }

    // Light left along 14 ways out. Those that go up make the hidden part of the sky, all of them the open side.
    osg::Vec4ub centre(int x, int y, int z) const
    {
        static const int Ways[14][3] = { {0, 0, 1}, {1, 0, 1}, {-1, 0, 1}, {0, 1, 1}, {0, -1, 1}, {1, 1, 1}, {-1, 1, 1}, {1, -1, 1}, {-1, -1, 1},
            {1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, -1} };
        osg::Vec3f open;
        float light = 0.0f, all = 0.0f;
        uint64_t lastSeen = ~0ull;
        const Block *b = nullptr;

        for (const int *w : Ways)
        {
            const float length = sqrtf((float)(w[0] * w[0] + w[1] * w[1] + w[2] * w[2])), up = w[2] / length;
            float met = 0.0f;

            // Up to 16 m, more and more loosely
            for (int s = 1; s * length <= 8.0f; s += s < 4 ? 1 : 2)
            {
                const int i = x + w[0] * s, j = y + w[1] * s, l = z + w[2] * s;
                const uint64_t k = key(i, j, l);

                if (k != lastSeen)
                {
                    const std::unordered_map<uint64_t, Block *>::const_iterator f = known.find(k);

                    b = f == known.end() ? nullptr : f->second;
                    lastSeen = k;
                }
                if (b)
                    met += b->leaves[inBlock(i, j, l)] * (s < 4 ? 1.0f : 2.0f);
            }
            // What a ray meets in a cube: area / volume x way through it
            const float left = expf(-Spread * met * length / (Side * Side));

            open += osg::Vec3f(w[0], w[1], w[2]) * (left / length);
            if (w[2] > 0)
            {
                light += left * up;
                all += up;
            }
        }
        if (open.normalize() < 0.05f)
            open.set(0.0f, 0.0f, 1.0f);
        return packed(osg::Vec4f(open, 1.0f - light / all));
    }
};

} // namespace

bool Canopy::measure(osg::Node *scenery)
{
    const double start = GfTimeClock();
    Collect all;
    Field field;
    unsigned points = 0;
    double sum = 0.0;

    scenery->accept(all);
    for (const Part &p : all.parts)
    {
        if (!p.leaves)
            continue;

        const osg::Vec3Array &v = static_cast<const osg::Vec3Array &>(*p.geometry->getVertexArray());
        osg::TriangleIndexFunctor<Corners> t;

        p.geometry->accept(t);
        for (size_t i = 0; i + 2 < t.list.size(); i += 3)
            field.add(v[t.list[i]] * p.place, v[t.list[i + 1]] * p.place, v[t.list[i + 2]] * p.place);
    }
    if (field.blocks.empty())
        return false;

    std::set<const osg::Array *> asked;

    for (const Part &p : all.parts)
        if (asked.insert(p.geometry->getVertexArray()).second)
            for (const osg::Vec3 &v : static_cast<const osg::Vec3Array &>(*p.geometry->getVertexArray()))
                field.want(v * p.place);
    field.measure();

    // Leaves and their soft edges share their points
    std::map<const osg::Array *, osg::ref_ptr<osg::Vec4ubArray> > done;

    for (const Part &p : all.parts)
    {
        const osg::Vec3Array &v = static_cast<const osg::Vec3Array &>(*p.geometry->getVertexArray());
        osg::ref_ptr<osg::Vec4ubArray> &result = done[&v];

        if (!result)
        {
            std::vector<osg::Vec4f> s(v.size());

            for (size_t i = 0; i < v.size(); i++)
                s[i] = field.sky(v[i] * p.place);
            if (p.grass)
            {
                // The foot of a tuft only sees the tuft
                osg::TriangleIndexFunctor<Corners> t;

                p.geometry->accept(t);
                for (size_t i = 0; i + 2 < t.list.size(); i += 3)
                {
                    float low = 1e9f, high = -1e9f, z[3];

                    for (int k = 0; k < 3; k++)
                    {
                        z[k] = (v[t.list[i + k]] * p.place).z();
                        low = std::min(low, z[k]);
                        high = std::max(high, z[k]);
                    }
                    for (int k = 0; k < 3; k++)
                        if (high - low > 0.05f && z[k] < low + 0.3f * (high - low))
                            s[t.list[i + k]].w() = std::max(s[t.list[i + k]].w(), 0.6f);
                }
            }

            result = new osg::Vec4ubArray(v.size());
            for (size_t i = 0; i < v.size(); i++)
            {
                (*result)[i] = packed(s[i]);
                if (p.leaves)
                {
                    points++;
                    sum += s[i].w();
                }
            }
            result->setNormalize(true);
            result->setBinding(osg::Array::BIND_PER_VERTEX);
        }
        p.geometry->setVertexAttribArray(Attribute, result.get());
    }
    GfLogInfo("Plants hide the sky: %u blocks, %u points, %.0f %% hidden on average in the leaves, %.2f s\n",
        (unsigned)field.blocks.size(), points, points ? 100.0 * sum / points : 0.0, GfTimeClock() - start);
    return true;
}

} // namespace osggraph
