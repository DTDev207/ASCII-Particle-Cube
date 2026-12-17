#include <iostream>
#include <vector>
#include <cmath>
#include <thread>
#include <chrono>
#include <string>
#include <utility>
#include <random>

const int WIDTH = 120;
const int HEIGHT = 45;

struct Vec3 {
    float x, y, z;
};

struct Particle {
    Vec3 position;
    Vec3 velocity;
};

struct Vec2 {
    int x, y;
};

// Rotation
Vec3 rotate(Vec3 p, float ax, float ay, float az) {

    // Rotate X
    float y1 = p.y * cos(ax) - p.z * sin(ax);
    float z1 = p.y * sin(ax) + p.z * cos(ax);
    p.y = y1;
    p.z = z1;

    // Rotate Y
    float x2 = p.x * cos(ay) + p.z * sin(ay);
    float z2 = -p.x * sin(ay) + p.z * cos(ay);
    p.x = x2;
    p.z = z2;

    // Rotate Z
    float x3 = p.x * cos(az) - p.y * sin(az);
    float y3 = p.x * sin(az) + p.y * cos(az);
    p.x = x3;
    p.y = y3;

    return p;
}

// Projection
Vec2 project(Vec3 p) {

    float fov = 80.0f;
    float distance = 4.0f;
    float z = p.z + distance;

    // Multiply x by 2 because terminal characters
    // are taller than they are wide
    int x = static_cast<int>(
        WIDTH / 2 + (p.x * fov * 2.0f) / z
    );

    int y = static_cast<int>(
        HEIGHT / 2 - (p.y * fov) / z
    );

    return {x, y};
}

// Draw a line using Bresenham's algorithm
void drawLine(std::vector<std::string>& buffer,
              Vec2 p0, Vec2 p1, char ch) {

    int dx = std::abs(p1.x - p0.x);
    int sx = p0.x < p1.x ? 1 : -1;

    int dy = -std::abs(p1.y - p0.y);
    int sy = p0.y < p1.y ? 1 : -1;

    int err = dx + dy;
    int e2;

    while (true) {

        if (p0.x >= 0 && p0.x < WIDTH &&
            p0.y >= 0 && p0.y < HEIGHT) {

            buffer[p0.y][p0.x] = ch;
        }

        if (p0.x == p1.x && p0.y == p1.y)
            break;

        e2 = 2 * err;

        if (e2 >= dy) {
            err += dy;
            p0.x += sx;
        }

        if (e2 <= dx) {
            err += dx;
            p0.y += sy;
        }
    }
}

void bounce(float& position, float& velocity, float min, float max) {
    position += velocity;

    if (position < min) {
        position = min;
        velocity = -velocity;
    } else if (position > max) {
        position = max;
        velocity = -velocity;
    }
}

int main() {

    // Make 8 vertices of the cube
    std::vector<Vec3> vertices = {
        {-1, -1, -1}, {1, -1, -1},
        {1, 1, -1}, {-1, 1, -1},
        {-1, -1, 1}, {1, -1, 1},
        {1, 1, 1}, {-1, 1, 1}
    };

    // Make 12 edges
    std::vector<std::pair<int, int>> edges = {
        {0, 1}, {1, 2}, {2, 3}, {3, 0},
        {4, 5}, {5, 6}, {6, 7}, {7, 4},
        {0, 4}, {1, 5}, {2, 6}, {3, 7}
    };

    float angleX = 0.0f;
    float angleY = 0.0f;
    float angleZ = 0.0f;

    // Clear screen and hide cursor
    std::cout << "\033[2J\033[?25l";

    // Particle system setup
    std::random_device rd;
    std::mt19937 gen(rd());

    std::uniform_real_distribution<float> pos(-0.9f, 0.9f);
    std::uniform_real_distribution<float> vel(-0.03f, 0.03f);

    const int numParticles = 60;

    std::vector<Particle> particles;
    particles.reserve(numParticles);

    for (int i = 0; i < numParticles; i++) {
        particles.push_back({
            {pos(gen), pos(gen), pos(gen)},
            {vel(gen), vel(gen), vel(gen)}
        });
    }

    while (true) {

        std::vector<std::string> buffer(
            HEIGHT, std::string(WIDTH, ' ')
        );

        std::vector<Vec2> projectedVertices;

        for (int i = 0; i < 8; ++i) {

            Vec3 rotated = rotate(
                vertices[i], angleX, angleY, angleZ
            );

            projectedVertices.push_back(project(rotated));
        }

        // Draw particles
        for (const auto& p : particles) {

            Vec3 rotated = rotate(
                p.position, angleX, angleY, angleZ
            );

            Vec2 projected = project(rotated);

            if (projected.x >= 0 && projected.x < WIDTH &&
                projected.y >= 0 && projected.y < HEIGHT) {

                buffer[projected.y][projected.x] = '*';
            }
        }

        // Draw edges
        for (const auto& edge : edges) {

            drawLine(
                buffer,
                projectedVertices[edge.first],
                projectedVertices[edge.second],
                '#'
            );
        }

        // Update particles
        for (auto& p : particles) {

            bounce(p.position.x, p.velocity.x, -1.0f, 1.0f);
            bounce(p.position.y, p.velocity.y, -1.0f, 1.0f);
            bounce(p.position.z, p.velocity.z, -1.0f, 1.0f);
        }

        // Move cursor to top left
        std::string frame = "\033[H";

        for (int i = 0; i < HEIGHT; ++i) {

            for (char ch : buffer[i]) {

                if (ch == '*') {
                    frame += "\033[95m";
                    frame += ch;
                    frame += "\033[0m";
                }
                else {
                    frame += ch;
                }
            }

            if (i < HEIGHT - 1) {
                frame += "\n";
            }

        }

        std::cout << frame << std::flush;

        // Update rotation
        angleX += 0.04f;
        angleY += 0.03f;
        angleZ += 0.02f;

        std::this_thread::sleep_for(
            std::chrono::milliseconds(30)
        );
    }

    return 0;
}