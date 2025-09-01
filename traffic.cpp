#include <SFML/Graphics.hpp>
#include <vector>
#include <algorithm>
#include <random>

enum class LightState { Red, Green, Yellow };

enum class IntersectionState { HorizontalGreen, HorizontalYellow, VerticalGreen, VerticalYellow };
IntersectionState intersectionState = IntersectionState::HorizontalGreen;
sf::Clock intersectionClock;

enum class CarDirection { LeftToRight, RightToLeft, BottomToTop };
struct Car {
    sf::RectangleShape shape;
    float speedPxPerSec;
    float originalSpeed; // store spawn speed
    CarDirection direction;  // Add this line
};

int maxCars = 12;           // initial limit
const int minCars = 1;
const int maxCarsLimit = 40; // max allowed by slider



class TrafficLight {
public:
    TrafficLight(float stopCoord, float otherCoord, bool vertical=false)
        : isVertical(vertical)
    {
        // durations (seconds)
        durations.red    = 6.f;
        durations.green  = 6.f;
        durations.yellow = 2.f;

        // traffic light body
        body.setSize({28.f, 80.f});
        body.setFillColor(sf::Color(40, 40, 40));

        if (isVertical) {
            // horizontal stop line (for vertical traffic)
            stopLine.setSize({100.f, 6.f});
            stopLine.setFillColor(sf::Color::White);
            stopLine.setPosition(otherCoord, stopCoord);

            // place body above intersection
            body.setPosition(otherCoord - 90.f, stopCoord + 40.f);
        } else {
            // vertical stop line (for horizontal traffic)
            stopLine.setSize({6.f, 100.f});
            stopLine.setFillColor(sf::Color::White);
            stopLine.setPosition(stopCoord, otherCoord);

            // place body beside intersection
            body.setPosition(stopCoord + 40.f, otherCoord - 90.f);
        }

        // setup lamps
        lampRed.setRadius(10.f);   lampRed.setFillColor(sf::Color::Red);
        lampYellow.setRadius(10.f);lampYellow.setFillColor(sf::Color(80,80,0));
        lampGreen.setRadius(10.f); lampGreen.setFillColor(sf::Color(0,120,0));

        lampRed.setPosition(body.getPosition() + sf::Vector2f(4.f, 6.f));
        lampYellow.setPosition(body.getPosition() + sf::Vector2f(4.f, 32.f));
        lampGreen.setPosition(body.getPosition() + sf::Vector2f(4.f, 58.f));
    }

    void update() {
        float t = clock.getElapsedTime().asSeconds();
        float cycle = durations.red + durations.green + durations.yellow;
        float mod = std::fmod(t, cycle);

        if (mod < durations.red)       state = LightState::Red;
        else if (mod < durations.red + durations.green) state = LightState::Green;
        else                            state = LightState::Yellow;

        // lamp colors
        lampRed.setFillColor( state==LightState::Red    ? sf::Color::Red    : sf::Color(90,0,0) );
        lampYellow.setFillColor( state==LightState::Yellow ? sf::Color::Yellow : sf::Color(90,90,0) );
        lampGreen.setFillColor( state==LightState::Green  ? sf::Color::Green  : sf::Color(0,60,0) );
    }

    void setState(LightState s) { 
    state = s; 
    // Update lamp colors immediately
    lampRed.setFillColor( state==LightState::Red ? sf::Color::Red : sf::Color(90,0,0) );
    lampYellow.setFillColor( state==LightState::Yellow ? sf::Color::Yellow : sf::Color(90,90,0) );
    lampGreen.setFillColor( state==LightState::Green ? sf::Color::Green : sf::Color(0,60,0) );

    }


    void draw(sf::RenderWindow& win){
        win.draw(stopLine);
        win.draw(body);
        win.draw(lampRed);
        win.draw(lampYellow);
        win.draw(lampGreen);
    }

    LightState getState() const { return state; }
    float getStopLineCoord() const { 
        return isVertical ? stopLine.getPosition().y : stopLine.getPosition().x; 
    }
    bool isVerticalLight() const { return isVertical; }

private:
    struct { float red, green, yellow; } durations{};
    sf::Clock clock;
    LightState state{LightState::Red};

    bool isVertical;
    sf::RectangleShape stopLine, body;
    sf::CircleShape lampRed, lampYellow, lampGreen;
};


int main() {
    const unsigned W = 1000, H = 600;
    sf::RenderWindow window(sf::VideoMode(W, H), "Traffic Sim - Step 1");
    window.setFramerateLimit(120);

    // road (two lanes, left -> right)
    const float roadTop = 260.f;
    const float laneHeight = 40.f;
    const float roadHeight = laneHeight * 2.f;
    sf::RectangleShape road({(float)W, roadHeight});
    road.setFillColor(sf::Color(70, 70, 70));
    road.setPosition(0, roadTop);

    // vertical road (two lanes, top -> bottom)
    const float roadLeft = 460.f;  // center x for vertical road
    const float laneWidth = 40.f;
    const float roadWidth = laneWidth * 2.f;

    sf::RectangleShape vRoad({roadWidth, (float)H});
    vRoad.setFillColor(sf::Color(70, 70, 70));
    vRoad.setPosition(roadLeft, 0.f);

    // vertical lane divider
    sf::RectangleShape vDivider({2.f, (float)H});
    vDivider.setFillColor(sf::Color(200,200,0));
    vDivider.setPosition(roadLeft + laneWidth, 0.f);


    // lane divider
    sf::RectangleShape divider({(float)W, 2.f});
    divider.setFillColor(sf::Color(200,200,0));
    divider.setPosition(0.f, roadTop + laneHeight);

    // traffic lights
    TrafficLight lightH(roadLeft, roadTop + laneHeight);  // horizontal (existing)
    TrafficLight lightV(roadLeft, roadTop, true); // vertical (placeholder stop line)

    // lanes Y (center of each lane for car placement)
    const float laneY[2] = { roadTop + 8.f, roadTop + laneHeight + 8.f };

    // X positions for each vertical lane (center of each lane)
    const float laneX[2] = { roadLeft + 8.f, roadLeft + laneWidth + 8.f };


    // car spawn config
    sf::Clock spawnClock;
    float spawnInterval = 1.4f; // seconds
    std::mt19937 rng{std::random_device{}()};
    std::uniform_real_distribution<float> speedDist(90.f, 140.f); // px/sec
    int nextLane = 0;

    std::vector<Car> cars;

        auto spawnCar = [&](int laneIdx, CarDirection dir = CarDirection::LeftToRight){
        Car c;
        c.direction = dir;
        c.originalSpeed = speedDist(rng);
        c.speedPxPerSec = c.originalSpeed;

        if (dir == CarDirection::LeftToRight) {
            c.shape = sf::RectangleShape({54.f, 26.f}); // horz car
            c.shape.setFillColor(sf::Color(220, 60, 60));
            c.shape.setPosition(-60.f, laneY[laneIdx]);
        } else if (dir == CarDirection::RightToLeft) {
            c.shape = sf::RectangleShape({54.f, 26.f});
            c.shape.setFillColor(sf::Color(60, 220, 60));
            c.shape.setPosition(W + 60.f, laneY[laneIdx]);
        } else if (dir == CarDirection::BottomToTop) {
            c.shape = sf::RectangleShape({26.f, 54.f}); // vertical car
            c.shape.setFillColor(sf::Color(60, 60, 220)); // blue
            c.shape.setPosition(laneX[laneIdx], H + 60.f); // spawn off bottom
        }

        cars.push_back(c);
    };




    sf::Clock dtClock;

    const float stopBuffer = 6.f; // stop a bit before the line
    const float gap = 10.f;       // min gap to car ahead (pixels)

    while (window.isOpen()) {
        // events
        sf::Event e;
        while (window.pollEvent(e)) {
            if (e.type == sf::Event::Closed) window.close();
        }

        if (e.type == sf::Event::KeyPressed) {
    if (e.key.code == sf::Keyboard::Up) {
        maxCars = std::min(maxCars + 1, maxCarsLimit);
    }
    if (e.key.code == sf::Keyboard::Down) {
        maxCars = std::max(maxCars - 1, minCars);
    }
}


        // delta time
        float dt = dtClock.restart().asSeconds();


        float stateT = intersectionClock.getElapsedTime().asSeconds();
        switch (intersectionState) {
            case IntersectionState::HorizontalGreen:
                if (stateT > 6.0f) { intersectionState = IntersectionState::HorizontalYellow; intersectionClock.restart(); }
                break;
            case IntersectionState::HorizontalYellow:
                if (stateT > 2.0f) { intersectionState = IntersectionState::VerticalGreen; intersectionClock.restart(); }
                break;
            case IntersectionState::VerticalGreen:
                if (stateT > 6.0f) { intersectionState = IntersectionState::VerticalYellow; intersectionClock.restart(); }
                break;
            case IntersectionState::VerticalYellow:
                if (stateT > 2.0f) { intersectionState = IntersectionState::HorizontalGreen; intersectionClock.restart(); }
                break;
        }


        // update traffic light
        switch (intersectionState) {
    case IntersectionState::HorizontalGreen:
        lightH.setState(LightState::Green);    // you need to add setState() to your class!
        lightV.setState(LightState::Red);
        break;
    case IntersectionState::HorizontalYellow:
        lightH.setState(LightState::Yellow);
        lightV.setState(LightState::Red);
        break;
    case IntersectionState::VerticalGreen:
        lightH.setState(LightState::Red);
        lightV.setState(LightState::Green);
        break;
    case IntersectionState::VerticalYellow:
        lightH.setState(LightState::Red);
        lightV.setState(LightState::Yellow);
        break;
}


                // Randomly choose direction - now 3 possible
        std::uniform_int_distribution<int> dirDist(0, 2);
        CarDirection chosenDir;
        if (dirDist(rng) == 0)
            chosenDir = CarDirection::LeftToRight;
        else if (dirDist(rng) == 1)
            chosenDir = CarDirection::RightToLeft;
        else
            chosenDir = CarDirection::BottomToTop;
            
        // Choose correct lane index for B2T (e.g. alternate between 0 and 1)
        int correctLane = 0;
        if (chosenDir == CarDirection::LeftToRight)
            correctLane = 1;
        else if (chosenDir == CarDirection::RightToLeft)
            correctLane = 0;
        else // BottomToTop
            correctLane = (nextLane++ % 2); // alternate lanes for B2T
            
        // Check spawn area is clear (expand to Y for B2T)
        bool clear = true;
        for (const auto& c : cars) {
            if (chosenDir == CarDirection::LeftToRight && c.shape.getPosition().x < 40.f)
                clear = false;
            if (chosenDir == CarDirection::RightToLeft && c.shape.getPosition().x > W - 40.f)
                clear = false;
            if (chosenDir == CarDirection::BottomToTop && c.shape.getPosition().y > H - 40.f)
                clear = false;
        }
        if (clear && cars.size() < size_t(maxCars)) {
    spawnCar(correctLane, chosenDir);
    spawnClock.restart();
}

        



        // sort indices per lane (left->right order)
        auto indicesLane = [&](int lane)->std::vector<size_t>{
            std::vector<size_t> idx;
            for (size_t i=0;i<cars.size();++i){
                float y = cars[i].shape.getPosition().y;
                if ((lane==0 && std::abs(y - laneY[0]) < 1e-2) ||
                    (lane==1 && std::abs(y - laneY[1]) < 1e-2)) {
                    idx.push_back(i);
                }
            }
            // for bottom-to-top (lane == 2 or whatever logic you use), sort bottommost first
        std::sort(idx.begin(), idx.end(), [&](size_t a, size_t b){
            if (lane == 0) // R2L, sort rightmost first
                return cars[a].shape.getPosition().x > cars[b].shape.getPosition().x;
            else if (lane == 1) // L2R, sort leftmost first
                return cars[a].shape.getPosition().x < cars[b].shape.getPosition().x;
            else // B2T
                return cars[a].shape.getPosition().y > cars[b].shape.getPosition().y; // bottom-most first
        });
                    return idx;
                };

        auto advanceLane = [&](int lane){
    auto idxs = indicesLane(lane);
    for (size_t k=0; k<idxs.size(); ++k) {
    Car& car = cars[idxs[k]];
    // Add this filter: process ONLY horizontal cars
    if (!(car.direction == CarDirection::LeftToRight || car.direction == CarDirection::RightToLeft))
        continue; // skip vertical cars, so they don't get moved side to side
        float x = car.shape.getPosition().x;
        float w = car.shape.getSize().x;
        float stopX;
        
        if (car.direction == CarDirection::LeftToRight) {
        stopX = roadLeft - w - stopBuffer;      // LEFT crosswalk
        } else {
        stopX = roadLeft + roadWidth - 6.f + stopBuffer; // RIGHT crosswalk (nose stops just before the line)
        }
        

        // CRITICAL: correct speed sign
        float desiredSpeed = (car.direction == CarDirection::LeftToRight) ? car.originalSpeed : -car.originalSpeed;

        float distanceToStop = stopX - x;

        // Stopping logic: (unchanged)
        if (car.direction == CarDirection::LeftToRight) {
            if (lightH.getState() == LightState::Red && distanceToStop > 0.f) {
                desiredSpeed = std::min(car.originalSpeed, distanceToStop); 
            } else if (lightH.getState() == LightState::Yellow && distanceToStop > 0.f) {
                desiredSpeed = std::min(car.originalSpeed, distanceToStop * 0.7f); 
            }
        } else {
            if (lightH.getState() == LightState::Red && distanceToStop < 0.f) {
                desiredSpeed = std::max(-car.originalSpeed, distanceToStop); 
            } else if (lightH.getState() == LightState::Yellow && distanceToStop < 0.f) {
                desiredSpeed = std::max(-car.originalSpeed, distanceToStop * 0.7f); 
            }
        }


        float speedForLight = desiredSpeed; // already set by your light logic above

// Now: compute speedForGap based on car ahead:

float speedForGap = (car.direction == CarDirection::LeftToRight) ? car.originalSpeed : -car.originalSpeed; // default no limit (go full speed)
if (k + 1 < idxs.size()) {
    Car& ahead = cars[idxs[k+1]];
    float aheadX = ahead.shape.getPosition().x;
    float aheadW = ahead.shape.getSize().x;
    float myX    = car.shape.getPosition().x;
    float myW    = car.shape.getSize().x;
    float dynamicGap = gap + std::abs(car.speedPxPerSec) * 0.05f;

    if (car.direction == CarDirection::LeftToRight) {
        float allowed = aheadX - myW - dynamicGap;
        // do not let my front move past allowed
        float maxSpeed = (allowed - myX) / dt;
        speedForGap = std::min(car.originalSpeed, maxSpeed);
        speedForGap = std::max(0.f, speedForGap); // never backup
    } else {
        float allowed = aheadX + aheadW + dynamicGap;
        float maxSpeed = (allowed - myX) / dt;
        speedForGap = std::max(-car.originalSpeed, maxSpeed);
        speedForGap = std::min(0.f, speedForGap); // never backup
    }
}

// Now, overall allowed speed is the most restrictive:
if (car.direction == CarDirection::LeftToRight) {
    desiredSpeed = std::min(speedForLight, speedForGap);
} else {
    desiredSpeed = std::max(speedForLight, speedForGap); // for negatives, "max" is more restrictive
}




        // --- Keep gap to car ahead (prevent merging/collision, robust for both directions) ---
if (k + 1 < idxs.size()) {
    Car& ahead = cars[idxs[k+1]];
    float aheadX = ahead.shape.getPosition().x;
    float aheadW = ahead.shape.getSize().x;
    float myX    = car.shape.getPosition().x;
    float myW    = car.shape.getSize().x;
    float reactionTime = 1.f; // seconds (adjust to taste, e.g., 0.5 means half a second gap at current speed)
    float dynamicGap = gap + std::max(0.f, std::abs(car.speedPxPerSec) * reactionTime);

    

    if (car.direction == CarDirection::LeftToRight) {
        // My nose (right edge) can't pass the tail (right edge) of the car ahead minus gap
        float allowed = aheadX - myW - dynamicGap;
        if (myX + desiredSpeed * dt > allowed) {
            desiredSpeed = (allowed - myX) / dt;
            desiredSpeed = std::max(0.f, desiredSpeed); // never allow backup
        }
    } else {
        // My nose (left edge) can't pass the nose (left edge) of the car ahead plus gap + their width
        float allowed = aheadX + aheadW + dynamicGap;
        if (myX + desiredSpeed * dt < allowed) {
            desiredSpeed = (allowed - myX) / dt;
            desiredSpeed = std::min(0.f, desiredSpeed); // never allow backup
        }
    }
}

        // --- Keep gap to car ahead (keep as is or adjust for direction, optional) ---

        float accel = 300.f; // px/sec^2
        float speedDiff = desiredSpeed - car.speedPxPerSec;
        float moveSpeed = car.speedPxPerSec + std::clamp(speedDiff, -accel*dt, accel*dt);

        // Prevent reversal:
        if (car.direction == CarDirection::LeftToRight) {
            moveSpeed = std::max(0.f, moveSpeed);
            car.shape.move(moveSpeed * dt, 0);
        } else {
            moveSpeed = std::min(0.f, moveSpeed);
            car.shape.move(moveSpeed * dt, 0);
        }
        car.speedPxPerSec = moveSpeed;
    }
};


auto advanceLaneVertical = [&](int lane){
    // Build a list of only B2T cars in this lane
    std::vector<size_t> idx;
    for (size_t i = 0; i < cars.size(); ++i) {
        if (cars[i].direction == CarDirection::BottomToTop) {
            float x = cars[i].shape.getPosition().x;
            if (std::abs(x - laneX[lane]) < 1e-2)
                idx.push_back(i);
        }
    }
    // Sort: top-most (smallest y) first
    std::sort(idx.begin(), idx.end(), [&](size_t a, size_t b){
        return cars[a].shape.getPosition().y < cars[b].shape.getPosition().y;
    });

    for (size_t k = 0; k < idx.size(); ++k) {
    Car& car = cars[idx[k]];
    if (car.direction != CarDirection::BottomToTop) continue;

    float y = car.shape.getPosition().y;
    float h = car.shape.getSize().y;
    float stopY = roadTop + roadHeight + stopBuffer;
    float distanceToStop = y - stopY;

    // --- Light logic ---
    float speedForLight = -car.originalSpeed;
    if (distanceToStop > 0.f) { // Only apply light if still below intersection
        if (lightV.getState() == LightState::Red) {
            speedForLight = std::max(-car.originalSpeed, -distanceToStop);
        } else if (lightV.getState() == LightState::Yellow) {
            speedForLight = std::max(-car.originalSpeed, -distanceToStop * 0.7f);
        }
    }

    // --- Gap logic ---
    float speedForGap = -car.originalSpeed;
    float aheadStopY = -10000.f;
    bool aheadCrossed = true;
    if (k > 0) { // Correct: for B2T, car ahead is at k-1!
    Car& ahead = cars[idx[k-1]];
    float myY     = car.shape.getPosition().y;
    float myH     = car.shape.getSize().y;
    float aheadY  = ahead.shape.getPosition().y;
    float aheadH  = ahead.shape.getSize().y;
    float reactionTime = 0.8f;
    float dynamicGap = gap + std::max(0.f, std::abs(car.speedPxPerSec) * reactionTime);
    // For B2T, ahead car's tail is at aheadY + aheadH:
    float allowed = aheadY + aheadH + dynamicGap;
    float maxSpeed = (allowed - myY) / dt;
    speedForGap = std::max(-car.originalSpeed, maxSpeed);
    speedForGap = std::min(0.f, speedForGap); // never move down
}
    

    // --- THE CRITICAL LOGIC FOR QUEUE UNLOCK ---
    // Only leader (k == 0) should check light AND gap
// --- STRICT LEAD CAR STOP-LINE ENFORCEMENT ---
float epsilon = 0.5f; // Precision buffer, adjust if needed
float noseY = y;      // SFML rectangles default y = top, so nose is y

float desiredSpeed;
if (k == 0) {
    // For LEAD car, obey light if *any part* of nose is before the stop line (not crossed yet)
    if (noseY + epsilon >= stopY) {
        // Still at/behind stop line: restrict by both light and gap
        desiredSpeed = std::max(speedForLight, speedForGap);
    } else {
        // Nose has fully crossed/entered the intersection: just maintain gap!
        desiredSpeed = speedForGap;
    }
} else {
    // Follower cars: always only care about gap (true vehicle queue)
    desiredSpeed = speedForGap;
}




    // --- Acceleration/Deceleration ---
    float accel = 300.f;
    float speedDiff = desiredSpeed - car.speedPxPerSec;
    float moveSpeed = car.speedPxPerSec + std::clamp(speedDiff, -accel*dt, accel*dt);
    moveSpeed = std::min(0.f, moveSpeed);
    if (std::abs(moveSpeed) < 1.f) moveSpeed = 0.f;

    car.shape.move(0, moveSpeed * dt);
    car.speedPxPerSec = moveSpeed;
}
};




                // Move cars based on their direction
        advanceLane(0);  // Top lane (right-to-left traffic)
        advanceLane(1);  // Bottom lane (left-to-right traffic)
        advanceLaneVertical(0);
        advanceLaneVertical(1);

            // remove cars that passed the screen
        cars.erase(std::remove_if(cars.begin(), cars.end(), [&](const Car& c){
            if (c.direction == CarDirection::LeftToRight)
                return c.shape.getPosition().x > W + 60.f;
            else if (c.direction == CarDirection::RightToLeft)
                return c.shape.getPosition().x < -60.f;
            else // BottomToTop
                return c.shape.getPosition().y < -60.f;
        }), cars.end());


        // draw
        window.clear(sf::Color(40,120,40)); // grass

        // draw roads
        window.draw(road);
        window.draw(divider);
        window.draw(vRoad);
        window.draw(vDivider);
        // Draw crosswalks (stop lines) at both edges of intersection
        sf::RectangleShape crosswalkL({6.f, 100.f});
        sf::RectangleShape crosswalkR({6.f, 100.f});
        crosswalkL.setFillColor(sf::Color::White);
        crosswalkR.setFillColor(sf::Color::White);
        crosswalkL.setPosition(roadLeft, roadTop); // left edge of vertical road
        crosswalkR.setPosition(roadLeft + roadWidth - 6.f, roadTop); // right edge
        window.draw(crosswalkL);
        window.draw(crosswalkR);
        // Draw crosswalks for B2T (top and bottom edges of intersection)
        sf::RectangleShape crosswalkB({100.f, 6.f});
        sf::RectangleShape crosswalkT({100.f, 6.f});
        crosswalkB.setFillColor(sf::Color::White);
        crosswalkT.setFillColor(sf::Color::White);
        // Bottom edge of intersection
        crosswalkB.setPosition(roadLeft, roadTop + roadHeight - 6.f);
        // Top edge of intersection
        crosswalkT.setPosition(roadLeft, roadTop);
        // (Re-use variables for left/right crosswalks if desired)
        window.draw(crosswalkB);
        window.draw(crosswalkT);
        

        // draw cars
        for (auto& c : cars)
            window.draw(c.shape);

        // draw lights
        lightH.draw(window);
        
        // ... your drawing code ...

// DISPLAY THE MAX CAR COUNT:
static sf::Font font;
static bool fontLoaded = false;
if (!fontLoaded) {
    fontLoaded = font.loadFromFile("arial.ttf"); // Must have this file!
}
sf::Text info;
info.setFont(font);
info.setCharacterSize(22);
info.setFillColor(sf::Color::White);
info.setPosition(10, 10);
info.setString("Max cars (UP ARROW/DOWN ARROW): " + std::to_string(maxCars));
window.draw(info);

// End of draw
window.display();



        window.display();
    }
    return 0;
}
