#include "coach.h"
#include "core/constants.h"
#include "entities/ball.h"
#include "entities/team.h"
#include "game/scene.h"
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <stdbool.h>

// Set to false to let the other team use their own logic (if you implement it)
// Set to true to test your logic on both teams
bool coach_both_teams = false;

/* -------------------------------------------------------------------------
 * Logic Functions
 *  TODO 1: You must implement the following functions in Phase 2.
 *        Each player in each team has its own functions.
 *        You can add new functions, but are NOT ALLOWED to remove
 *        the existing functions or change their structure.
 * -------------------------------------------------------------------------
 * ⚠️ STUDENT RULES FOR PHASE 2:
 * You are restricted to modifying ONLY specific variables in each function:
 *
 * 1. MOVEMENT FUNCTIONS (movement_logic_X_Y):
 * Allowed: player->velocity
 * Goal:    Determine the direction and speed of movement.
 *
 * 2. SHOOTING FUNCTIONS (shooting_logic_X_Y):
 * Allowed: ball->velocity
 * Goal:    Determine the direction and power of the kick/pass.
 *
 * 3. CHANGE STATE FUNCTIONS (change_state_logic_X_Y):
 * Allowed: player->state
 * Goal:    Switch between IDLE, MOVING, SHOOTING, or INTERCEPTING.
 *
 * NOTE: Directly modifying any other attributes will be flagged as a violation.
 * Thank you for your attention to this matter!
 * ------------------------------------------------------------------------- */

float distanceFormShootingLine (Player* possessor, Player* targetPlayer, Player* opponent) {
    float dy = targetPlayer->position.y - possessor->position.y;
    float dx = targetPlayer->position.x - possessor->position.x;
    float ny = opponent->position.y - possessor->position.y;
    float nx = opponent->position.x - possessor->position.x;

    return fabs((double)dx * ny - dy * nx) / sqrt((double)dy * dy + dx * dx);
}
float distanceFormShootingLineLocation (Player* possessor, Vec2* targetLocation, Player* opponent) {
    float dy = targetLocation->y - possessor->position.y;
    float dx = targetLocation->x - possessor->position.x;
    float ny = opponent->position.y - possessor->position.y;
    float nx = opponent->position.x - possessor->position.x;

    return fabs((double)dx * ny - dy * nx) / sqrt((double)dy * dy + dx * dx);
}
int isOpponentOnTheWay (Player* possessor, Player* targetPlayer, Player* opponent) {
    float minY = fmin(possessor->position.y, targetPlayer->position.y) - PLAYER_RADIUS;
    float minX = fmin(possessor->position.x, targetPlayer->position.x) - PLAYER_RADIUS;
    float maxY = fmax(possessor->position.y, targetPlayer->position.y) + PLAYER_RADIUS;
    float maxX = fmax(possessor->position.x, targetPlayer->position.x) + PLAYER_RADIUS;

    if (opponent->position.x >= minX && opponent->position.x <= maxX && opponent->position.y >= minY && opponent->position.y <= maxY)
        return 1;

    return 0;
}
int isOpponentOnTheLocationWay (Player* possessor, Vec2* targetLocation, Player* opponent) {
    float minY = fmin(possessor->position.y, targetLocation->y) - PLAYER_RADIUS;
    float minX = fmin(possessor->position.x, targetLocation->x) - PLAYER_RADIUS;
    float maxY = fmax(possessor->position.y, targetLocation->y) + PLAYER_RADIUS;
    float maxX = fmax(possessor->position.x, targetLocation->x) + PLAYER_RADIUS;

    if (opponent->position.x >= minX && opponent->position.x <= maxX && opponent->position.y >= minY && opponent->position.y <= maxY)
        return 1;

    return 0;
}
float distanceCalculator (Player* possessor, struct Ball* ball) {
    Vec2 distanceVector;
    distanceVector.x = possessor->position.x - ball->position.x;
    distanceVector.y = possessor->position.y - ball->position.y;

    return lengthVec2(&distanceVector);
}
float distanceFromOpponentCalculator (Player* possessor, Player* opponent) {
    Vec2 distanceVector;
    distanceVector.x = possessor->position.x - opponent->position.x;
    distanceVector.y = possessor->position.y - opponent->position.y;

    return lengthVec2(&distanceVector);
}
float distanceFromLocationAndOpponentCalculator (Vec2 location, Player* opponent) {
    Vec2 distanceVector;
    distanceVector.x = location.x - opponent->position.x;
    distanceVector.y = location.y - opponent->position.y;

    return lengthVec2(&distanceVector);
}
int isPlayerOutOfFieldY (Player* possessor, Scene* scene) {
    float maxSpeed = MAX_PLAYER_VELOCITY * possessor->talents.agility / 10.0f;

    if (possessor->position.y <= PITCH_Y + PLAYER_RADIUS) {
        possessor->velocity.y = maxSpeed * 0.5f;
        return 1;
    }
    if (possessor->position.y >= PITCH_Y + PITCH_H - PLAYER_RADIUS) {
        possessor->velocity.y = -maxSpeed * 0.5f;
        return 1;
    }
    return 0;
}
int isPlayerOutOfFieldX (Player* possessor, Scene* scene) {
    float maxSpeed = MAX_PLAYER_VELOCITY * possessor->talents.agility / 10.0f;

    if (possessor->position.x <= PITCH_X + PLAYER_RADIUS) {
        possessor->velocity.x = maxSpeed * 0.5f;
        return 1;
    }
    if (possessor->position.x >= SCREEN_WIDTH - PITCH_X - PLAYER_RADIUS) {
        possessor->velocity.x = -maxSpeed * 0.5f;
        return 1;
    }
    return 0;
}

/* Team 1 movement logic */
void movement_logic_1_0(struct Player *self, struct Scene *scene) {
    float maxSpeed = MAX_PLAYER_VELOCITY * self->talents.agility / 10;
    struct Vec2 ballDistance;
    ballDistance.x = scene->ball->position.x - self->position.x;
    ballDistance.y = scene->ball->position.y - self->position.y;

    Vec2 goalDistance;
    goalDistance.x = SCREEN_WIDTH - PITCH_X - self->position.x;
    goalDistance.y = CENTER_Y - self->position.y;


    if (scene->ball->possessor == self) {
        self->velocity.x = maxSpeed;

        float minDistantFromOpponent = SCREEN_WIDTH;
        for (int i = 0; i < PLAYER_COUNT; i++) {

            if (distanceFromOpponentCalculator(self, scene->second_team->players[i]) <= minDistantFromOpponent) {

                minDistantFromOpponent = distanceFromOpponentCalculator(self, scene->second_team->players[i]);
            }
        }

        if (minDistantFromOpponent < PLAYER_RADIUS * 4)
            self->velocity.y = goalDistance.y / lengthVec2(&goalDistance) * maxSpeed * 0.5;
        else
            self->velocity.y = 0.0f;
    }
    else {
        if (scene->ball->last_team == 2 || (scene->ball->possessor != NULL && scene->ball->possessor->team == 2)
            || (scene->ball->possessor == NULL && scene->ball->position.x > CENTER_X)) {
            float distance = lengthVec2(&ballDistance);

            if (distance > 0.0f) {
                if (!isPlayerOutOfFieldX(self, scene))
                    self->velocity.x = maxSpeed * ballDistance.x / distance;
                if (!isPlayerOutOfFieldY(self, scene))
                    self->velocity.y = maxSpeed * ballDistance.y / distance;
            }
            else {
                self->velocity.x = 0.0f;
                self->velocity.y = 0.0f;
            }
        }
        else {
            float distance = lengthVec2(&goalDistance);

            if (self->position.x > CENTER_X) {

                if (scene->ball->possessor == NULL && scene->ball->last_team == 1 && dotProduct(&ballDistance, &scene->ball->velocity) < 0
                    && distanceCalculator(self, scene->ball) <= distanceCalculator(scene->first_team->players[2], scene->ball)
                    && distanceCalculator(self, scene->ball) <= distanceCalculator(scene->first_team->players[3], scene->ball)
                    && distanceCalculator(self, scene->ball) <= distanceCalculator(scene->first_team->players[4], scene->ball)) {

                    self->velocity.x = maxSpeed * ballDistance.x / distanceCalculator(self, scene->ball);
                    self->velocity.y = maxSpeed * ballDistance.y / distanceCalculator(self, scene->ball);
                }
                else {
                    float clearY = CENTER_Y;
                    Vec2 playerDestination;
                    playerDestination.x = CENTER_X + (PITCH_W / 2 - fabs(scene->ball->position.x - self->position.x)) / 4 - self->position.x;

                    float minDistantFromOpponent;
                    float maxDistantFromOpponent = 0;

                    if (scene->ball->position.y > CENTER_Y) {
                        for (int i = 0; i < (int)PITCH_H / 5; i++) {
                            minDistantFromOpponent = PITCH_W;

                            for (int j = 0; j < PLAYER_COUNT; j++) {
                                Vec2 location;
                                location.x = CENTER_X + PITCH_W / 4;
                                location.y = (float)i + CENTER_Y;

                                if (distanceFromLocationAndOpponentCalculator(location, scene->first_team->players[j]) <= minDistantFromOpponent)
                                    minDistantFromOpponent = distanceFromLocationAndOpponentCalculator(location, scene->first_team->players[j]);


                                if (maxDistantFromOpponent < minDistantFromOpponent) {
                                    maxDistantFromOpponent = minDistantFromOpponent;
                                    clearY = location.y;
                                }
                            }
                        }
                    }
                    else {
                        for (int i = -(int)PITCH_H / 5; i < 0; i++) {
                            minDistantFromOpponent = PITCH_W;

                            for (int j = 0; j < PLAYER_COUNT; j++) {
                                Vec2 location;
                                location.x = CENTER_X + PITCH_W / 4;
                                location.y = (float)i + CENTER_Y;

                                if (distanceFromLocationAndOpponentCalculator(location, scene->first_team->players[j]) <= minDistantFromOpponent)
                                    minDistantFromOpponent = distanceFromLocationAndOpponentCalculator(location, scene->first_team->players[j]);


                                if (maxDistantFromOpponent < minDistantFromOpponent) {
                                    maxDistantFromOpponent = minDistantFromOpponent;
                                    clearY = location.y;
                                }
                            }
                        }
                    }

                    playerDestination.y = clearY - self->position.y;
                    float length = lengthVec2(&playerDestination);

                    if (length > 0.0f) {
                        if (!isPlayerOutOfFieldX(self, scene))
                            self->velocity.x = maxSpeed * playerDestination.x / length;
                        if (!isPlayerOutOfFieldY(self, scene))
                            self->velocity.y = maxSpeed * playerDestination.y / length;
                    }
                    else {
                        self->velocity.x = 0.0f;
                        self->velocity.y = 0.0f;
                    }
                }
            }
            else {
                if (scene->ball->possessor == NULL && scene->ball->last_team == 1 && dotProduct(&ballDistance, &scene->ball->velocity) < 0) {
                    if (distanceCalculator(self, scene->ball) <= distanceCalculator(scene->first_team->players[2], scene->ball)
                    && distanceCalculator(self, scene->ball) <= distanceCalculator(scene->first_team->players[3], scene->ball)
                    && distanceCalculator(self, scene->ball) <= distanceCalculator(scene->first_team->players[4], scene->ball)) {

                        self->velocity.x = maxSpeed * ballDistance.x / distanceCalculator(self, scene->ball);
                        self->velocity.y = maxSpeed * ballDistance.y / distanceCalculator(self, scene->ball);
                    }
                    else {
                        self->velocity.x = maxSpeed;
                        self->velocity.y = 0.0f;
                    }
                }
                else {
                    self->velocity.x = maxSpeed;
                    self->velocity.y = 0.0f;
                }
            }
        }
    }

    for (int i = 0; i < 6; i++) {
        struct Player* teammate = (self->team == 1) ? scene->first_team->players[i] : scene->second_team->players[i];
        if (teammate == self)
            continue;

        Vec2 distance;
        distance.x = self->position.x - teammate->position.x;
        distance.y = self->position.y - teammate->position.y;
        float length = lengthVec2(&distance);

        if (length > 0.001f && length < PLAYER_RADIUS * 2.5f) {
            float pushSpeed = (MAX_PLAYER_VELOCITY * self->talents.agility / 10.0f) * 0.5f;
            self->velocity.x += (distance.x / length) * pushSpeed;
            self->velocity.y += (distance.y / length) * pushSpeed;
        }

        Player* opponent = (self->team == 2) ? scene->first_team->players[i] : scene->second_team->players[i];

        distance.x = self->position.x - opponent->position.x;
        distance.y = self->position.y - opponent->position.y;
        length = lengthVec2(&distance);

        if (length > 0.001f && length < PLAYER_RADIUS * 2.5f) {
            float pushForce = (MAX_PLAYER_VELOCITY * self->talents.agility / 10.0f) * 0.5f;
            self->velocity.x += (distance.x / length) * pushForce;
            self->velocity.y += (distance.y / length) * pushForce;
        }
    }

    isPlayerOutOfFieldX(self, scene);
    isPlayerOutOfFieldY(self, scene);

    if (self->velocity.x > maxSpeed)
        self->velocity.x = maxSpeed;
    if (self->velocity.x < -maxSpeed)
        self->velocity.x = -maxSpeed;
    if (self->velocity.y > maxSpeed)
        self->velocity.y = maxSpeed;
    if (self->velocity.y < -maxSpeed)
        self->velocity.y = -maxSpeed;
}
void movement_logic_1_1(struct Player *self, struct Scene *scene) {
    Vec2 ballDistance;
    ballDistance.x = scene->ball->position.x - self->position.x;
    ballDistance.y = scene->ball->position.y - self->position.y;
    float length = lengthVec2(&ballDistance);
    float maxSpeed = MAX_PLAYER_VELOCITY * self->talents.agility / 10;

    if (self->position.x <= PITCH_X + 50.0f) {
        ballDistance.x = CENTER_X - 350 - self->position.x;
        ballDistance.y = CENTER_Y - self->position.y;
        length = lengthVec2(&ballDistance);

        self->velocity.x = maxSpeed * ballDistance.x / length;
        self->velocity.y = maxSpeed * ballDistance.y / length;
    }
    else {
        if (scene->ball->position.x > CENTER_X) {
            float maxX = fmin(scene->first_team->players[2]->position.x, scene->first_team->players[3]->position.x);
            maxX = fmin(maxX, scene->first_team->players[4]->position.x);
            maxX -= 20.0f;

            if (scene->ball->position.x > maxX) {
                float xDistanceBall = scene->ball->position.x - PITCH_X;

                if (fabs(xDistanceBall) < 1.0f)
                    xDistanceBall = 1.0f;

                float ballLineSlope = (scene->ball->position.y - CENTER_Y) / xDistanceBall;

                float targetY = CENTER_Y + (self->position.x - PITCH_X) * ballLineSlope;

                if (targetY < PITCH_Y + PLAYER_RADIUS * 2)
                    targetY = PITCH_Y + PLAYER_RADIUS * 2;
                if (targetY > PITCH_Y + PITCH_H - PLAYER_RADIUS * 2)
                    targetY = PITCH_Y + PITCH_H - PLAYER_RADIUS * 2;

                if (self->position.y < targetY - 1.0f)
                    self->velocity.y = maxSpeed;
                else if (self->position.y > targetY + 1.0f)
                    self->velocity.y = -maxSpeed;
                else
                    self->velocity.y = 0.0f;

                self->velocity.x = 0.0f;
            }
        }
        else {
            float maxX = fmin(scene->first_team->players[2]->position.x, scene->first_team->players[3]->position.x);
            maxX = fmin(maxX, scene->first_team->players[4]->position.x);
            maxX -= 20.0f;

            if (scene->ball->position.x > maxX) {
                float xDistanceBall = scene->ball->position.x - PITCH_X;
                if (xDistanceBall == 0)
                    xDistanceBall = 0.1f;

                if (fabs(xDistanceBall) < 1.0f)
                    xDistanceBall = 1.0f;

                float ballLineSlope = (scene->ball->position.y - CENTER_Y) / xDistanceBall;

                float targetY = CENTER_Y + (self->position.x - PITCH_X) * ballLineSlope;

                if (targetY < PITCH_Y + PLAYER_RADIUS * 2)
                    targetY = PITCH_Y + PLAYER_RADIUS * 2;
                if (targetY > PITCH_Y + PITCH_H - PLAYER_RADIUS * 2)
                    targetY = PITCH_Y + PITCH_H - PLAYER_RADIUS * 2;

                if (self->position.y < targetY - 1.0f)
                    self->velocity.y = maxSpeed;
                else if (self->position.y > targetY + 1.0f)
                    self->velocity.y = -maxSpeed;
                else
                    self->velocity.y = 0.0f;

                self->velocity.x = 0.0f;
            }
            else {
                if (distanceCalculator(self, scene->ball) < distanceCalculator(scene->first_team->players[2], scene->ball)
                    && distanceCalculator(self, scene->ball) < distanceCalculator(scene->first_team->players[3], scene->ball)
                    && distanceCalculator(self, scene->ball) < distanceCalculator(scene->first_team->players[4], scene->ball)) {

                    if (length > 0.0f) {
                        if (!isPlayerOutOfFieldX(self, scene))
                            self->velocity.x = maxSpeed * ballDistance.x / length;
                        if (!isPlayerOutOfFieldY(self, scene))
                            self->velocity.y = maxSpeed * ballDistance.y / length;
                    }
                    else {
                        self->velocity.x = 0.0f;
                        self->velocity.y = 0.0f;
                    }
                    }
                else {
                    Vec2 baseLocationVector;
                    baseLocationVector.x = scene->ball->position.x - self->position.x;
                    baseLocationVector.y = scene->ball->position.y - self->position.y;

                    float distance = lengthVec2(&baseLocationVector);

                    if (distance > 0.0f) {
                        if (!isPlayerOutOfFieldY(self, scene))
                            self->velocity.x = maxSpeed * baseLocationVector.x / distance;
                        if (!isPlayerOutOfFieldY(self, scene))
                            self->velocity.y = maxSpeed * baseLocationVector.y / distance;
                    }
                    else {
                        self->velocity.x = 0.0f;
                        self->velocity.y = 0.0f;
                    }
                }
            }
        }

        for (int i = 0; i < 6; i++) {
            struct Player* teammate = (self->team == 1) ? scene->first_team->players[i] : scene->second_team->players[i];
            if (teammate == self)
                continue;

            Vec2 distance;
            distance.x = self->position.x - teammate->position.x;
            distance.y = self->position.y - teammate->position.y;
            float length = lengthVec2(&distance);

            if (length > 0.001f && length < PLAYER_RADIUS * 2.5f) {
                float pushSpeed = (MAX_PLAYER_VELOCITY * self->talents.agility / 10.0f) * 0.5f;
                self->velocity.x += (distance.x / length) * pushSpeed;
                self->velocity.y += (distance.y / length) * pushSpeed;
            }

            Player* opponent = (self->team == 2) ? scene->first_team->players[i] : scene->second_team->players[i];

            distance.x = self->position.x - opponent->position.x;
            distance.y = self->position.y - opponent->position.y;
            length = lengthVec2(&distance);

            if (length > 0.001f && length < PLAYER_RADIUS * 2.5f) {
                float pushForce = (MAX_PLAYER_VELOCITY * self->talents.agility / 10.0f) * 0.5f;
                self->velocity.x += (distance.x / length) * pushForce;
                self->velocity.y += (distance.y / length) * pushForce;
            }
        }

        isPlayerOutOfFieldX(self, scene);
    }

    isPlayerOutOfFieldY(self, scene);

    if (self->velocity.x > maxSpeed)
        self->velocity.x = maxSpeed;
    if (self->velocity.x < -maxSpeed)
        self->velocity.x = -maxSpeed;
    if (self->velocity.y > maxSpeed)
        self->velocity.y = maxSpeed;
    if (self->velocity.y < -maxSpeed)
        self->velocity.y = -maxSpeed;
}
void movement_logic_1_2(struct Player *self, struct Scene *scene) {
    float maxSpeed = MAX_PLAYER_VELOCITY * self->talents.agility / 10;
    Vec2 distanceVector;
    float length;

    if (scene->ball->possessor == self) {
        self->velocity.x = maxSpeed;
        self->velocity.y = 0.0f;
    }
    else {
        if (scene->ball->last_team == 2 || (scene->ball->possessor != NULL && scene->ball->possessor->team == 2)) {
            if (scene->ball->position.x <= CENTER_X) {
                if (distanceCalculator(self, scene->ball) <= distanceCalculator(scene->first_team->players[3], scene->ball)
                    && distanceCalculator(self, scene->ball) <= distanceCalculator(scene->first_team->players[4], scene->ball)) {
                    distanceVector.x = scene->ball->position.x - self->position.x;
                    distanceVector.y = scene->ball->position.y - self->position.y;
                    length = lengthVec2(&distanceVector);

                    if (self->position.x > scene->first_team->players[0]->position.x - PITCH_W / 8) {
                        self->velocity.x = 0.0f;
                        self->velocity.y = 0.0f;
                    }
                    else if (length > 0.0f) {
                        self->velocity.x = maxSpeed * distanceVector.x / length;
                        self->velocity.y = maxSpeed * distanceVector.y / length;
                    }
                    else {
                        self->velocity.x = 0.0f;
                        self->velocity.y = 0.0f;
                    }
                    }
                else {
                    Vec2 destination;
                    destination.x = scene->ball->position.x - 100.0f - self->position.x;
                    destination.y = CENTER_Y - 120.0f - self->position.y;
                    float distance = lengthVec2(&destination);

                    for (int i = 0; i < 6; i++) {
                        if (i == 2)
                            continue;

                        float distToTeammate = sqrt(pow(scene->first_team->players[i]->position.x - self->position.x, 2) +
                                                   pow(scene->first_team->players[i]->position.y - self->position.y, 2));

                        if (distToTeammate < PLAYER_RADIUS * 3) {
                            destination.y += (self->position.y > scene->first_team->players[i]->position.y) ? 50.0f : -50.0f;
                        }
                    }

                    if (distance > 0.0f) {
                        if (self->position.x - scene->first_team->players[1]->position.x <= 50) {
                            if (!isPlayerOutOfFieldX(self, scene)) {
                                self->velocity.x = maxSpeed;
                            }
                        }
                        else
                                self->velocity.x = maxSpeed * destination.x / distance;

                        if (!isPlayerOutOfFieldY(self, scene))
                            self->velocity.y = maxSpeed * destination.y / distance;
                    }
                    else {
                        self->velocity.x = 0.0f;
                        self->velocity.y = 0.0f;
                    }
                }
            }
            else {
                if (self->position.x <= CENTER_X) {
                    Vec2 destination;
                    destination.x = scene->ball->position.x - 100.0f - self->position.x;
                    destination.y = CENTER_Y - 120.0f - self->position.y;
                    float distance = lengthVec2(&destination);

                    for (int i = 0; i < 6; i++) {
                        if (i == 2)
                            continue;

                        float distToTeammate = sqrt(pow(scene->first_team->players[i]->position.x - self->position.x, 2) +
                                                   pow(scene->first_team->players[i]->position.y - self->position.y, 2));

                        if (distToTeammate < PLAYER_RADIUS * 3) {
                            destination.y += (self->position.y > scene->first_team->players[i]->position.y) ? 50.0f : -50.0f;
                        }
                    }

                    if (distance > 0.0f) {
                        if (self->position.x - scene->first_team->players[1]->position.x <= 50) {
                            if (!isPlayerOutOfFieldX(self, scene)) {
                                self->velocity.x = maxSpeed;
                            }
                        }
                        else
                            self->velocity.x = maxSpeed * destination.x / distance;

                        if (!isPlayerOutOfFieldY(self, scene))
                            self->velocity.y = maxSpeed * destination.y / distance;
                    }
                    else {
                        self->velocity.x = 0.0f;
                        self->velocity.y = 0.0f;
                    }
                }
                else {
                    distanceVector.x = scene->ball->position.x - self->position.x;
                    distanceVector.y = scene->ball->position.y - self->position.y;

                    if (dotProduct(&distanceVector, &scene->ball->velocity) < 0) {
                        if (distanceCalculator(self, scene->ball) <= distanceCalculator(scene->first_team->players[3], scene->ball)
                        && distanceCalculator(self, scene->ball) <= distanceCalculator(scene->first_team->players[4], scene->ball)) {
                            length = lengthVec2(&distanceVector);

                            if (length > 0.0f) {
                                self->velocity.x = maxSpeed * distanceVector.x / length;
                                self->velocity.y = maxSpeed * distanceVector.y / length;
                            }
                            else {
                                self->velocity.x = 0.0f;
                                self->velocity.y = 0.0f;
                            }
                        }
                        else {
                            Vec2 destination;
                            destination.x = scene->ball->position.x - 100.0f - self->position.x;
                            destination.y = CENTER_Y - 120.0f - self->position.y;
                            float distance = lengthVec2(&destination);

                            for (int i = 0; i < 6; i++) {
                                if (i == 2)
                                    continue;

                                float distToTeammate = sqrt(pow(scene->first_team->players[i]->position.x - self->position.x, 2) +
                                                           pow(scene->first_team->players[i]->position.y - self->position.y, 2));

                                if (distToTeammate < PLAYER_RADIUS * 3) {
                                    destination.y += (self->position.y > scene->first_team->players[i]->position.y) ? 50.0f : -50.0f;
                                }
                            }

                            if (distance > 0.0f) {
                                if (self->position.x - scene->first_team->players[1]->position.x <= 50) {
                                    if (!isPlayerOutOfFieldX(self, scene)) {
                                        self->velocity.x = maxSpeed;
                                    }
                                }
                                else
                                    self->velocity.x = maxSpeed * destination.x / distance;

                                if (!isPlayerOutOfFieldY(self, scene))
                                    self->velocity.y = maxSpeed * destination.y / distance;
                            }
                            else {
                                self->velocity.x = 0.0f;
                                self->velocity.y = 0.0f;
                            }
                        }
                    }
                    else {
                        Vec2 destination;
                        destination.x = scene->ball->position.x - 100.0f - self->position.x;
                        destination.y = CENTER_Y - 120.0f - self->position.y;
                        float distance = lengthVec2(&destination);

                        for (int i = 0; i < 6; i++) {
                            if (i == 2)
                                continue;

                            float distToTeammate = sqrt(pow(scene->first_team->players[i]->position.x - self->position.x, 2) +
                                                       pow(scene->first_team->players[i]->position.y - self->position.y, 2));

                            if (distToTeammate < PLAYER_RADIUS * 3) {
                                destination.y += (self->position.y > scene->first_team->players[i]->position.y) ? 50.0f : -50.0f;
                            }
                        }

                        if (distance > 0.0f) {
                            if (self->position.x - scene->first_team->players[1]->position.x <= 50) {
                                if (!isPlayerOutOfFieldX(self, scene)) {
                                    self->velocity.x = maxSpeed;
                                }
                            }
                            else
                                self->velocity.x = maxSpeed * destination.x / distance;

                            if (!isPlayerOutOfFieldY(self, scene))
                                self->velocity.y = maxSpeed * destination.y / distance;
                        }
                        else {
                            self->velocity.x = 0.0f;
                            self->velocity.y = 0.0f;
                        }
                    }
                }
            }
        }
        else {
            if (scene->ball->position.x > CENTER_X + PITCH_W / 3) {
                if (scene->ball->velocity.x <= maxSpeed && scene->ball->velocity.x >= -maxSpeed)
                    self->velocity.x = scene->ball->velocity.x;
                else
                    self->velocity.x = maxSpeed;

                self->velocity.y = 0.0f;
            }
            else if (scene->ball->possessor == NULL) {
                distanceVector.x = scene->ball->position.x - self->position.x;
                distanceVector.y = scene->ball->position.y - self->position.y;

                if (dotProduct(&distanceVector, &scene->ball->velocity) < 0) {
                    if (distanceCalculator(self, scene->ball) <= distanceCalculator(scene->first_team->players[3], scene->ball)
                    && distanceCalculator(self, scene->ball) <= distanceCalculator(scene->first_team->players[4], scene->ball)) {
                        length = lengthVec2(&distanceVector);

                        if (length > 0.0f) {
                            self->velocity.x = maxSpeed * distanceVector.x / length;
                            self->velocity.y = maxSpeed * distanceVector.y / length;
                        }
                        else {
                            self->velocity.x = 0.0f;
                            self->velocity.y = 0.0f;
                        }
                    }
                    else {
                        Vec2 destination;
                        destination.x = scene->ball->position.x - 100.0f - self->position.x;
                        destination.y = CENTER_Y - 120.0f - self->position.y;
                        float distance = lengthVec2(&destination);

                        for (int i = 0; i < 6; i++) {
                            if (i == 2)
                                continue;

                            float distToTeammate = sqrt(pow(scene->first_team->players[i]->position.x - self->position.x, 2) +
                                                       pow(scene->first_team->players[i]->position.y - self->position.y, 2));

                            if (distToTeammate < PLAYER_RADIUS * 3) {
                                destination.y += (self->position.y > scene->first_team->players[i]->position.y) ? 50.0f : -50.0f;
                            }
                        }

                        if (distance > 0.0f) {
                            if (self->position.x - scene->first_team->players[1]->position.x <= 50) {
                                if (!isPlayerOutOfFieldX(self, scene)) {
                                    self->velocity.x = maxSpeed;
                                }
                            }
                            else
                                self->velocity.x = maxSpeed * destination.x / distance;

                            if (!isPlayerOutOfFieldY(self, scene))
                                self->velocity.y = maxSpeed * destination.y / distance;
                        }
                        else {
                            self->velocity.x = 0.0f;
                            self->velocity.y = 0.0f;
                        }
                    }
                }
                else {
                    Vec2 destination;
                    destination.x = scene->ball->position.x - 100.0f - self->position.x;
                    destination.y = CENTER_Y - 120.0f - self->position.y;
                    float distance = lengthVec2(&destination);

                    for (int i = 0; i < 6; i++) {
                        if (i == 2)
                            continue;

                        float distToTeammate = sqrt(pow(scene->first_team->players[i]->position.x - self->position.x, 2) +
                                                   pow(scene->first_team->players[i]->position.y - self->position.y, 2));

                        if (distToTeammate < PLAYER_RADIUS * 3) {
                            destination.y += (self->position.y > scene->first_team->players[i]->position.y) ? 50.0f : -50.0f;
                        }
                    }

                    if (distance > 0.0f) {
                        if (self->position.x - scene->first_team->players[1]->position.x <= 50) {
                            if (!isPlayerOutOfFieldX(self, scene)) {
                                self->velocity.x = maxSpeed;
                            }
                        }
                        else
                            self->velocity.x = maxSpeed * destination.x / distance;

                        if (!isPlayerOutOfFieldY(self, scene))
                            self->velocity.y = maxSpeed * destination.y / distance;
                    }
                    else {
                        self->velocity.x = 0.0f;
                        self->velocity.y = 0.0f;
                    }
                }
            }
            else {
                Vec2 destination;
                destination.x = scene->ball->position.x - 100.0f - self->position.x;
                destination.y = CENTER_Y - 120.0f - self->position.y;
                float distance = lengthVec2(&destination);

                for (int i = 0; i < 6; i++) {
                    if (i == 2)
                        continue;

                    float distToTeammate = sqrt(pow(scene->first_team->players[i]->position.x - self->position.x, 2) +
                                               pow(scene->first_team->players[i]->position.y - self->position.y, 2));

                    if (distToTeammate < PLAYER_RADIUS * 3) {
                        destination.y += (self->position.y > scene->first_team->players[i]->position.y) ? 50.0f : -50.0f;
                    }
                }

                if (distance > 0.0f) {
                    if (self->position.x - scene->first_team->players[1]->position.x <= 50) {
                        if (!isPlayerOutOfFieldX(self, scene)) {
                            self->velocity.x = maxSpeed;
                        }
                    }
                    else
                            self->velocity.x = maxSpeed * destination.x / distance;

                    if (!isPlayerOutOfFieldY(self, scene))
                        self->velocity.y = maxSpeed * destination.y / distance;
                }
                else {
                    self->velocity.x = 0.0f;
                    self->velocity.y = 0.0f;
                }
            }
        }
    }

    for (int i = 0; i < 6; i++) {
        struct Player* teammate = (self->team == 1) ? scene->first_team->players[i] : scene->second_team->players[i];
        if (teammate == self)
            continue;

        Vec2 distance;
        distance.x = self->position.x - teammate->position.x;
        distance.y = self->position.y - teammate->position.y;
        float length = lengthVec2(&distance);

        if (length > 0.001f && length < PLAYER_RADIUS * 2.5f) {
            float pushSpeed = (MAX_PLAYER_VELOCITY * self->talents.agility / 10.0f) * 0.5f;
            self->velocity.x += (distance.x / length) * pushSpeed;
            self->velocity.y += (distance.y / length) * pushSpeed;
        }

        Player* opponent = (self->team == 2) ? scene->first_team->players[i] : scene->second_team->players[i];

        distance.x = self->position.x - opponent->position.x;
        distance.y = self->position.y - opponent->position.y;
        length = lengthVec2(&distance);

        if (length > 0.001f && length < PLAYER_RADIUS * 2.5f) {
            float pushForce = (MAX_PLAYER_VELOCITY * self->talents.agility / 10.0f) * 0.5f;
            self->velocity.x += (distance.x / length) * pushForce;
            self->velocity.y += (distance.y / length) * pushForce;
        }
    }

    isPlayerOutOfFieldX(self, scene);
    isPlayerOutOfFieldY(self, scene);

    if (self->velocity.x > maxSpeed)
        self->velocity.x = maxSpeed;
    if (self->velocity.x < -maxSpeed)
        self->velocity.x = -maxSpeed;
    if (self->velocity.y > maxSpeed)
        self->velocity.y = maxSpeed;
    if (self->velocity.y < -maxSpeed)
        self->velocity.y = -maxSpeed;
}
void movement_logic_1_3(struct Player *self, struct Scene *scene) {
    float maxSpeed = MAX_PLAYER_VELOCITY * self->talents.agility / 10;
    Vec2 distanceVector;
    float length;

    if (scene->ball->possessor == self) {
        self->velocity.x = maxSpeed;
        self->velocity.y = 0.0f;
    }
    else {
        if (scene->ball->last_team == 2 || (scene->ball->possessor != NULL && scene->ball->possessor->team == 2)) {
            if (scene->ball->position.x <= CENTER_X) {
                if (distanceCalculator(self, scene->ball) <= distanceCalculator(scene->first_team->players[2], scene->ball)
                    && distanceCalculator(self, scene->ball) <= distanceCalculator(scene->first_team->players[4], scene->ball)) {
                    distanceVector.x = scene->ball->position.x - self->position.x;
                    distanceVector.y = scene->ball->position.y - self->position.y;
                    length = lengthVec2(&distanceVector);

                    if (self->position.x > scene->first_team->players[0]->position.x - PITCH_W / 8) {
                        self->velocity.x = 0.0f;
                        self->velocity.y = 0.0f;
                    }
                    else if (length > 0.0f) {
                        self->velocity.x = maxSpeed * distanceVector.x / length;
                        self->velocity.y = maxSpeed * distanceVector.y / length;
                    }
                    else {
                        self->velocity.x = 0.0f;
                        self->velocity.y = 0.0f;
                    }
                }
                else {
                    Vec2 destination;
                    destination.x = scene->ball->position.x - 100.0f - self->position.x;
                    destination.y = CENTER_Y - self->position.y;
                    float distance = lengthVec2(&destination);

                    for (int i = 0; i < 6; i++) {
                        if (i == 3) continue;
                        float distToTeammate = sqrt(pow(scene->first_team->players[i]->position.x - self->position.x, 2) +
                                                   pow(scene->first_team->players[i]->position.y - self->position.y, 2));
                        if (distToTeammate < PLAYER_RADIUS * 3) {
                            destination.y += (self->position.y > scene->first_team->players[i]->position.y) ? 50.0f : -50.0f;
                        }
                    }

                    if (distance > 0.0f) {
                        if (self->position.x - scene->first_team->players[1]->position.x <= 50) {
                            if (!isPlayerOutOfFieldX(self, scene)) self->velocity.x = maxSpeed;
                        } else {
                            self->velocity.x = maxSpeed * destination.x / distance;
                        }
                        if (!isPlayerOutOfFieldY(self, scene)) self->velocity.y = maxSpeed * destination.y / distance;
                    }
                    else {
                        self->velocity.x = 0.0f;
                        self->velocity.y = 0.0f;
                    }
                }
            }
            else {
                if (self->position.x < CENTER_X) {
                    Vec2 destination;
                    destination.x = scene->ball->position.x - 100.0f - self->position.x;
                    destination.y = CENTER_Y - self->position.y;
                    float distance = lengthVec2(&destination);

                    for (int i = 0; i < 6; i++) {
                        if (i == 3) continue;
                        float distToTeammate = sqrt(pow(scene->first_team->players[i]->position.x - self->position.x, 2) +
                                                   pow(scene->first_team->players[i]->position.y - self->position.y, 2));
                        if (distToTeammate < PLAYER_RADIUS * 3) {
                            destination.y += (self->position.y > scene->first_team->players[i]->position.y) ? 50.0f : -50.0f;
                        }
                    }

                    if (distance > 0.0f) {
                        if (self->position.x - scene->first_team->players[1]->position.x <= 50) {
                            if (!isPlayerOutOfFieldX(self, scene)) self->velocity.x = maxSpeed;
                        } else {
                            self->velocity.x = maxSpeed * destination.x / distance;
                        }
                        if (!isPlayerOutOfFieldY(self, scene)) self->velocity.y = maxSpeed * destination.y / distance;
                    }
                    else {
                        self->velocity.x = 0.0f;
                        self->velocity.y = 0.0f;
                    }
                }
                else {
                    distanceVector.x = scene->ball->position.x - self->position.x;
                    distanceVector.y = scene->ball->position.y - self->position.y;

                    if (dotProduct(&distanceVector, &scene->ball->velocity) < 0) {
                        if (distanceCalculator(self, scene->ball) <= distanceCalculator(scene->first_team->players[2], scene->ball)
                        && distanceCalculator(self, scene->ball) <= distanceCalculator(scene->first_team->players[4], scene->ball)) {
                            length = lengthVec2(&distanceVector);

                            if (length > 0.0f) {
                                self->velocity.x = maxSpeed * distanceVector.x / length;
                                self->velocity.y = maxSpeed * distanceVector.y / length;
                            }
                            else {
                                self->velocity.x = 0.0f;
                                self->velocity.y = 0.0f;
                            }
                        }
                        else {
                            Vec2 destination;
                            destination.x = scene->ball->position.x - 100.0f - self->position.x;
                            destination.y = CENTER_Y - self->position.y;
                            float distance = lengthVec2(&destination);

                            for (int i = 0; i < 6; i++) {
                                if (i == 3) continue;
                                float distToTeammate = sqrt(pow(scene->first_team->players[i]->position.x - self->position.x, 2) +
                                                           pow(scene->first_team->players[i]->position.y - self->position.y, 2));
                                if (distToTeammate < PLAYER_RADIUS * 3) {
                                    destination.y += (self->position.y > scene->first_team->players[i]->position.y) ? 50.0f : -50.0f;
                                }
                            }

                            if (distance > 0.0f) {
                                if (self->position.x - scene->first_team->players[1]->position.x <= 50) {
                                    if (!isPlayerOutOfFieldX(self, scene)) self->velocity.x = maxSpeed;
                                } else {
                                    self->velocity.x = maxSpeed * destination.x / distance;
                                }
                                if (!isPlayerOutOfFieldY(self, scene)) self->velocity.y = maxSpeed * destination.y / distance;
                            }
                            else {
                                self->velocity.x = 0.0f;
                                self->velocity.y = 0.0f;
                            }
                        }
                    }
                }
            }
        }
        else {
            if (scene->ball->position.x > CENTER_X + PITCH_W / 3) {
                if (scene->ball->velocity.x <= maxSpeed && scene->ball->velocity.x >= -maxSpeed)
                    self->velocity.x = scene->ball->velocity.x;
                else
                    self->velocity.x = maxSpeed;
                self->velocity.y = 0.0f;
            }
            else if (scene->ball->possessor == NULL) {
                distanceVector.x = scene->ball->position.x - self->position.x;
                distanceVector.y = scene->ball->position.y - self->position.y;

                if (dotProduct(&distanceVector, &scene->ball->velocity) < 0) {
                    if (distanceCalculator(self, scene->ball) <= distanceCalculator(scene->first_team->players[2], scene->ball)
                    && distanceCalculator(self, scene->ball) <= distanceCalculator(scene->first_team->players[4], scene->ball)) {
                        length = lengthVec2(&distanceVector);

                        if (length > 0.0f) {
                            self->velocity.x = maxSpeed * distanceVector.x / length;
                            self->velocity.y = maxSpeed * distanceVector.y / length;
                        }
                        else {
                            self->velocity.x = 0.0f;
                            self->velocity.y = 0.0f;
                        }
                    }
                    else {
                        Vec2 destination;
                        destination.x = scene->ball->position.x - 100.0f - self->position.x;
                        destination.y = CENTER_Y - self->position.y;
                        float distance = lengthVec2(&destination);

                        for (int i = 0; i < 6; i++) {
                            if (i == 3) continue;
                            float distToTeammate = sqrt(pow(scene->first_team->players[i]->position.x - self->position.x, 2) +
                                                       pow(scene->first_team->players[i]->position.y - self->position.y, 2));
                            if (distToTeammate < PLAYER_RADIUS * 3) {
                                destination.y += (self->position.y > scene->first_team->players[i]->position.y) ? 50.0f : -50.0f;
                            }
                        }

                        if (distance > 0.0f) {
                            if (self->position.x - scene->first_team->players[1]->position.x <= 50) {
                                if (!isPlayerOutOfFieldX(self, scene)) self->velocity.x = maxSpeed;
                            } else {
                                self->velocity.x = maxSpeed * destination.x / distance;
                            }
                            if (!isPlayerOutOfFieldY(self, scene)) self->velocity.y = maxSpeed * destination.y / distance;
                        }
                        else {
                            self->velocity.x = 0.0f;
                            self->velocity.y = 0.0f;
                        }
                    }
                }
                else {
                    Vec2 destination;
                    destination.x = scene->ball->position.x - 100.0f - self->position.x;
                    destination.y = CENTER_Y - self->position.y;
                    float distance = lengthVec2(&destination);

                    for (int i = 0; i < 6; i++) {
                        if (i == 3) continue;
                        float distToTeammate = sqrt(pow(scene->first_team->players[i]->position.x - self->position.x, 2) +
                                                   pow(scene->first_team->players[i]->position.y - self->position.y, 2));
                        if (distToTeammate < PLAYER_RADIUS * 3) {
                            destination.y += (self->position.y > scene->first_team->players[i]->position.y) ? 50.0f : -50.0f;
                        }
                    }

                    if (distance > 0.0f) {
                        if (self->position.x - scene->first_team->players[1]->position.x <= 50) {
                            if (!isPlayerOutOfFieldX(self, scene)) self->velocity.x = maxSpeed;
                        } else {
                            self->velocity.x = maxSpeed * destination.x / distance;
                        }
                        if (!isPlayerOutOfFieldY(self, scene)) self->velocity.y = maxSpeed * destination.y / distance;
                    }
                    else {
                        self->velocity.x = 0.0f;
                        self->velocity.y = 0.0f;
                    }
                }
            }
            else {
                Vec2 destination;
                destination.x = scene->ball->position.x - 100.0f - self->position.x;
                destination.y = CENTER_Y - self->position.y;
                float distance = lengthVec2(&destination);

                for (int i = 0; i < 6; i++) {
                    if (i == 3) continue;
                    float distToTeammate = sqrt(pow(scene->first_team->players[i]->position.x - self->position.x, 2) +
                                               pow(scene->first_team->players[i]->position.y - self->position.y, 2));
                    if (distToTeammate < PLAYER_RADIUS * 3) {
                        destination.y += (self->position.y > scene->first_team->players[i]->position.y) ? 50.0f : -50.0f;
                    }
                }

                if (distance > 0.0f) {
                    if (self->position.x - scene->first_team->players[1]->position.x <= 50) {
                        if (!isPlayerOutOfFieldX(self, scene)) self->velocity.x = maxSpeed;
                    } else {
                        self->velocity.x = maxSpeed * destination.x / distance;
                    }
                    if (!isPlayerOutOfFieldY(self, scene)) self->velocity.y = maxSpeed * destination.y / distance;
                }
                else {
                    self->velocity.x = 0.0f;
                    self->velocity.y = 0.0f;
                }
            }
        }
    }

    for (int i = 0; i < 6; i++) {
        struct Player* teammate = (self->team == 1) ? scene->first_team->players[i] : scene->second_team->players[i];
        if (teammate == self)
            continue;

        Vec2 distance;
        distance.x = self->position.x - teammate->position.x;
        distance.y = self->position.y - teammate->position.y;
        float length = lengthVec2(&distance);

        if (length > 0.001f && length < PLAYER_RADIUS * 2.5f) {
            float pushSpeed = (MAX_PLAYER_VELOCITY * self->talents.agility / 10.0f) * 0.5f;
            self->velocity.x += (distance.x / length) * pushSpeed;
            self->velocity.y += (distance.y / length) * pushSpeed;
        }

        Player* opponent = (self->team == 2) ? scene->first_team->players[i] : scene->second_team->players[i];

        distance.x = self->position.x - opponent->position.x;
        distance.y = self->position.y - opponent->position.y;
        length = lengthVec2(&distance);

        if (length > 0.001f && length < PLAYER_RADIUS * 2.5f) {
            float pushForce = (MAX_PLAYER_VELOCITY * self->talents.agility / 10.0f) * 0.5f;
            self->velocity.x += (distance.x / length) * pushForce;
            self->velocity.y += (distance.y / length) * pushForce;
        }
    }

    isPlayerOutOfFieldX(self, scene);
    isPlayerOutOfFieldY(self, scene);

    if (self->velocity.x > maxSpeed)
        self->velocity.x = maxSpeed;
    if (self->velocity.x < -maxSpeed)
        self->velocity.x = -maxSpeed;
    if (self->velocity.y > maxSpeed)
        self->velocity.y = maxSpeed;
    if (self->velocity.y < -maxSpeed)
        self->velocity.y = -maxSpeed;
}
void movement_logic_1_4(struct Player *self, struct Scene *scene) {
    float maxSpeed = MAX_PLAYER_VELOCITY * self->talents.agility / 10;
    Vec2 distanceVector;
    float length;

    if (scene->ball->possessor == self) {
        self->velocity.x = maxSpeed;
        self->velocity.y = 0.0f;
    }
    else {
        if (scene->ball->last_team == 2 || (scene->ball->possessor != NULL && scene->ball->possessor->team == 2)) {
            if (scene->ball->position.x <= CENTER_X) {
                if (distanceCalculator(self, scene->ball) <= distanceCalculator(scene->first_team->players[2], scene->ball)
                    && distanceCalculator(self, scene->ball) <= distanceCalculator(scene->first_team->players[3], scene->ball)) {
                    distanceVector.x = scene->ball->position.x - self->position.x;
                    distanceVector.y = scene->ball->position.y - self->position.y;
                    length = lengthVec2(&distanceVector);

                    if (self->position.x > scene->first_team->players[0]->position.x - PITCH_W / 8) {
                        self->velocity.x = 0.0f;
                        self->velocity.y = 0.0f;
                    }
                    else if (length > 0.0f) {
                        self->velocity.x = maxSpeed * distanceVector.x / length;
                        self->velocity.y = maxSpeed * distanceVector.y / length;
                    }
                    else {
                        self->velocity.x = 0.0f;
                        self->velocity.y = 0.0f;
                    }
                }
                else {
                    Vec2 destination;
                    destination.x = scene->ball->position.x - 100.0f - self->position.x;
                    destination.y = CENTER_Y + 120.0f - self->position.y;
                    float distance = lengthVec2(&destination);

                    for (int i = 0; i < 6; i++) {
                        if (i == 4) continue;
                        float distToTeammate = sqrt(pow(scene->first_team->players[i]->position.x - self->position.x, 2) +
                                                   pow(scene->first_team->players[i]->position.y - self->position.y, 2));
                        if (distToTeammate < PLAYER_RADIUS * 3) {
                            destination.y += (self->position.y > scene->first_team->players[i]->position.y) ? 50.0f : -50.0f;
                        }
                    }

                    if (distance > 0.0f) {
                        if (self->position.x - scene->first_team->players[1]->position.x <= 50) {
                            if (!isPlayerOutOfFieldX(self, scene)) self->velocity.x = maxSpeed;
                        } else {
                            self->velocity.x = maxSpeed * destination.x / distance;
                        }
                        if (!isPlayerOutOfFieldY(self, scene)) self->velocity.y = maxSpeed * destination.y / distance;
                    }
                    else {
                        self->velocity.x = 0.0f;
                        self->velocity.y = 0.0f;
                    }
                }
            }
            else {
                if (self->position.x < CENTER_X) {
                    Vec2 destination;
                    destination.x = scene->ball->position.x - 100.0f - self->position.x;
                    destination.y = CENTER_Y + 120.0f - self->position.y;
                    float distance = lengthVec2(&destination);

                    for (int i = 0; i < 6; i++) {
                        if (i == 4) continue;
                        float distToTeammate = sqrt(pow(scene->first_team->players[i]->position.x - self->position.x, 2) +
                                                   pow(scene->first_team->players[i]->position.y - self->position.y, 2));
                        if (distToTeammate < PLAYER_RADIUS * 3) {
                            destination.y += (self->position.y > scene->first_team->players[i]->position.y) ? 50.0f : -50.0f;
                        }
                    }

                    if (distance > 0.0f) {
                        if (self->position.x - scene->first_team->players[1]->position.x <= 50) {
                            if (!isPlayerOutOfFieldX(self, scene)) self->velocity.x = maxSpeed;
                        } else {
                            self->velocity.x = maxSpeed * destination.x / distance;
                        }
                        if (!isPlayerOutOfFieldY(self, scene)) self->velocity.y = maxSpeed * destination.y / distance;
                    }
                    else {
                        self->velocity.x = 0.0f;
                        self->velocity.y = 0.0f;
                    }
                }
                else {
                    distanceVector.x = scene->ball->position.x - self->position.x;
                    distanceVector.y = scene->ball->position.y - self->position.y;

                    if (dotProduct(&distanceVector, &scene->ball->velocity) < 0) {
                        if (distanceCalculator(self, scene->ball) <= distanceCalculator(scene->first_team->players[2], scene->ball)
                        && distanceCalculator(self, scene->ball) <= distanceCalculator(scene->first_team->players[3], scene->ball)) {
                            length = lengthVec2(&distanceVector);

                            if (length > 0.0f) {
                                self->velocity.x = maxSpeed * distanceVector.x / length;
                                self->velocity.y = maxSpeed * distanceVector.y / length;
                            }
                            else {
                                self->velocity.x = 0.0f;
                                self->velocity.y = 0.0f;
                            }
                        }
                        else {
                            Vec2 destination;
                            destination.x = scene->ball->position.x - 100.0f - self->position.x;
                            destination.y = CENTER_Y + 120.0f - self->position.y;
                            float distance = lengthVec2(&destination);

                            for (int i = 0; i < 6; i++) {
                                if (i == 4) continue;
                                float distToTeammate = sqrt(pow(scene->first_team->players[i]->position.x - self->position.x, 2) +
                                                           pow(scene->first_team->players[i]->position.y - self->position.y, 2));
                                if (distToTeammate < PLAYER_RADIUS * 3) {
                                    destination.y += (self->position.y > scene->first_team->players[i]->position.y) ? 50.0f : -50.0f;
                                }
                            }

                            if (distance > 0.0f) {
                                if (self->position.x - scene->first_team->players[1]->position.x <= 50) {
                                    if (!isPlayerOutOfFieldX(self, scene)) self->velocity.x = maxSpeed;
                                } else {
                                    self->velocity.x = maxSpeed * destination.x / distance;
                                }
                                if (!isPlayerOutOfFieldY(self, scene)) self->velocity.y = maxSpeed * destination.y / distance;
                            }
                            else {
                                self->velocity.x = 0.0f;
                                self->velocity.y = 0.0f;
                            }
                        }
                    }
                    else {
                        Vec2 destination;
                        destination.x = scene->ball->position.x - 100.0f - self->position.x;
                        destination.y = CENTER_Y + 120.0f - self->position.y;
                        float distance = lengthVec2(&destination);

                        for (int i = 0; i < 6; i++) {
                            if (i == 4) continue;
                            float distToTeammate = sqrt(pow(scene->first_team->players[i]->position.x - self->position.x, 2) +
                                                       pow(scene->first_team->players[i]->position.y - self->position.y, 2));
                            if (distToTeammate < PLAYER_RADIUS * 3) {
                                destination.y += (self->position.y > scene->first_team->players[i]->position.y) ? 50.0f : -50.0f;
                            }
                        }

                        if (distance > 0.0f) {
                            if (self->position.x - scene->first_team->players[1]->position.x <= 50) {
                                if (!isPlayerOutOfFieldX(self, scene)) self->velocity.x = maxSpeed;
                            } else {
                                self->velocity.x = maxSpeed * destination.x / distance;
                            }
                            if (!isPlayerOutOfFieldY(self, scene)) self->velocity.y = maxSpeed * destination.y / distance;
                        }
                        else {
                            self->velocity.x = 0.0f;
                            self->velocity.y = 0.0f;
                        }
                    }
                }
            }
        }
        else {
            if (scene->ball->position.x > CENTER_X + PITCH_W / 3) {
                if (scene->ball->velocity.x <= maxSpeed && scene->ball->velocity.x >= -maxSpeed)
                    self->velocity.x = scene->ball->velocity.x;
                else
                    self->velocity.x = maxSpeed;
                self->velocity.y = 0.0f;
            }
            else if (scene->ball->possessor == NULL) {
                distanceVector.x = scene->ball->position.x - self->position.x;
                distanceVector.y = scene->ball->position.y - self->position.y;

                if (dotProduct(&distanceVector, &scene->ball->velocity) < 0) {
                    if (distanceCalculator(self, scene->ball) <= distanceCalculator(scene->first_team->players[2], scene->ball)
                    && distanceCalculator(self, scene->ball) <= distanceCalculator(scene->first_team->players[3], scene->ball)) {
                        length = lengthVec2(&distanceVector);

                        if (length > 0.0f) {
                            self->velocity.x = maxSpeed * distanceVector.x / length;
                            self->velocity.y = maxSpeed * distanceVector.y / length;
                        }
                        else {
                            self->velocity.x = 0.0f;
                            self->velocity.y = 0.0f;
                        }
                    }
                    else {
                        Vec2 destination;
                        destination.x = scene->ball->position.x - 100.0f - self->position.x;
                        destination.y = CENTER_Y + 120.0f - self->position.y;
                        float distance = lengthVec2(&destination);

                        for (int i = 0; i < 6; i++) {
                            if (i == 4) continue;
                            float distToTeammate = sqrt(pow(scene->first_team->players[i]->position.x - self->position.x, 2) +
                                                       pow(scene->first_team->players[i]->position.y - self->position.y, 2));
                            if (distToTeammate < PLAYER_RADIUS * 3) {
                                destination.y += (self->position.y > scene->first_team->players[i]->position.y) ? 50.0f : -50.0f;
                            }
                        }

                        if (distance > 0.0f) {
                            if (self->position.x - scene->first_team->players[1]->position.x <= 50) {
                                if (!isPlayerOutOfFieldX(self, scene)) self->velocity.x = maxSpeed;
                            } else {
                                self->velocity.x = maxSpeed * destination.x / distance;
                            }
                            if (!isPlayerOutOfFieldY(self, scene)) self->velocity.y = maxSpeed * destination.y / distance;
                        }
                        else {
                            self->velocity.x = 0.0f;
                            self->velocity.y = 0.0f;
                        }
                    }
                }
                else {
                    Vec2 destination;
                    destination.x = scene->ball->position.x - 100.0f - self->position.x;
                    destination.y = CENTER_Y + 120.0f - self->position.y;
                    float distance = lengthVec2(&destination);

                    for (int i = 0; i < 6; i++) {
                        if (i == 4) continue;
                        float distToTeammate = sqrt(pow(scene->first_team->players[i]->position.x - self->position.x, 2) +
                                                   pow(scene->first_team->players[i]->position.y - self->position.y, 2));
                        if (distToTeammate < PLAYER_RADIUS * 3) {
                            destination.y += (self->position.y > scene->first_team->players[i]->position.y) ? 50.0f : -50.0f;
                        }
                    }

                    if (distance > 0.0f) {
                        if (self->position.x - scene->first_team->players[1]->position.x <= 50) {
                            if (!isPlayerOutOfFieldX(self, scene)) self->velocity.x = maxSpeed;
                        } else {
                            self->velocity.x = maxSpeed * destination.x / distance;
                        }
                        if (!isPlayerOutOfFieldY(self, scene)) self->velocity.y = maxSpeed * destination.y / distance;
                    }
                    else {
                        self->velocity.x = 0.0f;
                        self->velocity.y = 0.0f;
                    }
                }
            }
            else {
                Vec2 destination;
                destination.x = scene->ball->position.x - 100.0f - self->position.x;
                destination.y = CENTER_Y + 120.0f - self->position.y;
                float distance = lengthVec2(&destination);

                for (int i = 0; i < 6; i++) {
                    if (i == 4) continue;
                    float distToTeammate = sqrt(pow(scene->first_team->players[i]->position.x - self->position.x, 2) +
                                               pow(scene->first_team->players[i]->position.y - self->position.y, 2));
                    if (distToTeammate < PLAYER_RADIUS * 3) {
                        destination.y += (self->position.y > scene->first_team->players[i]->position.y) ? 50.0f : -50.0f;
                    }
                }

                if (distance > 0.0f) {
                    if (self->position.x - scene->first_team->players[1]->position.x <= 50) {
                        if (!isPlayerOutOfFieldX(self, scene)) self->velocity.x = maxSpeed;
                    } else {
                        self->velocity.x = maxSpeed * destination.x / distance;
                    }
                    if (!isPlayerOutOfFieldY(self, scene)) self->velocity.y = maxSpeed * destination.y / distance;
                }
                else {
                    self->velocity.x = 0.0f;
                    self->velocity.y = 0.0f;
                }
            }
        }
    }

    for (int i = 0; i < 6; i++) {
        struct Player* teammate = (self->team == 1) ? scene->first_team->players[i] : scene->second_team->players[i];
        if (teammate == self)
            continue;

        Vec2 distance;
        distance.x = self->position.x - teammate->position.x;
        distance.y = self->position.y - teammate->position.y;
        float length = lengthVec2(&distance);

        if (length > 0.001f && length < PLAYER_RADIUS * 2.5f) {
            float pushSpeed = (MAX_PLAYER_VELOCITY * self->talents.agility / 10.0f) * 0.5f;
            self->velocity.x += (distance.x / length) * pushSpeed;
            self->velocity.y += (distance.y / length) * pushSpeed;
        }

        Player* opponent = (self->team == 2) ? scene->first_team->players[i] : scene->second_team->players[i];

        distance.x = self->position.x - opponent->position.x;
        distance.y = self->position.y - opponent->position.y;
        length = lengthVec2(&distance);

        if (length > 0.001f && length < PLAYER_RADIUS * 2.5f) {
            float pushForce = (MAX_PLAYER_VELOCITY * self->talents.agility / 10.0f) * 0.5f;
            self->velocity.x += (distance.x / length) * pushForce;
            self->velocity.y += (distance.y / length) * pushForce;
        }
    }

    isPlayerOutOfFieldX(self, scene);
    isPlayerOutOfFieldY(self, scene);

    if (self->velocity.x > maxSpeed)
        self->velocity.x = maxSpeed;
    if (self->velocity.x < -maxSpeed)
        self->velocity.x = -maxSpeed;
    if (self->velocity.y > maxSpeed)
        self->velocity.y = maxSpeed;
    if (self->velocity.y < -maxSpeed)
        self->velocity.y = -maxSpeed;
}
void movement_logic_1_5(struct Player *self, struct Scene *scene) {
    float maxSpeed = MAX_PLAYER_VELOCITY * self->talents.agility / 10;
    float goalKeeperSpeedLimiter = 0.8f;
    float boxWidth = 80.0f, boxHeight = 200.0f;
    float length;
    int toMove = 1;

    float finalXVelocity, finalYVelocity;

    Vec2 distanceVector;
    distanceVector.x = scene->ball->position.x - self->position.x;
    distanceVector.y = scene->ball->position.y - self->position.y;
    length = lengthVec2(&distanceVector);

    if (length == 0.0f) {
        self->velocity.x = 0.0f;
        self->velocity.y = 0.0f;
        return;
    }

    finalXVelocity = maxSpeed * distanceVector.x / length;
    finalYVelocity = maxSpeed * distanceVector.y / length;

    if ((self->position.y >= CENTER_Y + boxHeight / 4 && finalYVelocity > 0 )
            || (self->position.y <= CENTER_Y - boxHeight / 4 && finalYVelocity < 0))
        finalYVelocity = 0.0f;

    if ((self->position.x >= PITCH_X + boxWidth / 2 && finalXVelocity > 0)
            || (self->position.x <= PITCH_X && finalXVelocity < 0))
        finalXVelocity = 0.0f;

    if (scene->ball->position.x < CENTER_X) {
        finalXVelocity *= goalKeeperSpeedLimiter;
        finalYVelocity *= goalKeeperSpeedLimiter;
    }

    self->velocity.x = finalXVelocity;
    self->velocity.y = finalYVelocity;

    isPlayerOutOfFieldX(self, scene);
    isPlayerOutOfFieldY(self, scene);

    if (self->velocity.x > maxSpeed)
        self->velocity.x = maxSpeed;
    if (self->velocity.x < -maxSpeed)
        self->velocity.x = -maxSpeed;
    if (self->velocity.y > maxSpeed)
        self->velocity.y = maxSpeed;
    if (self->velocity.y < -maxSpeed)
        self->velocity.y = -maxSpeed;
}

/* Team 2 movement logic */
void movement_logic_2_0(struct Player *self, struct Scene *scene) {
    float maxSpeed = MAX_PLAYER_VELOCITY * self->talents.agility / 10;
    struct Vec2 ballDistance;
    ballDistance.x = scene->ball->position.x - self->position.x;
    ballDistance.y = scene->ball->position.y - self->position.y;

    Vec2 goalDistance;
    goalDistance.x = PITCH_X - self->position.x;
    goalDistance.y = CENTER_Y - self->position.y;


    if (scene->ball->possessor == self) {
        self->velocity.x = -maxSpeed;

        float minDistantFromOpponent = PITCH_W;
        for (int i = 0; i < PLAYER_COUNT; i++) {

            if (distanceFromOpponentCalculator(self, scene->first_team->players[i]) <= minDistantFromOpponent) {

                minDistantFromOpponent = distanceFromOpponentCalculator(self, scene->first_team->players[i]);
            }
        }

        if (minDistantFromOpponent < PLAYER_RADIUS * 4)
            self->velocity.y = goalDistance.y / lengthVec2(&goalDistance) * maxSpeed * 0.5;
        else
            self->velocity.y = 0.0f;
    }
    else {
        if (scene->ball->last_team == 1 || (scene->ball->possessor != NULL && scene->ball->possessor->team == 1)
            || (scene->ball->possessor == NULL && scene->ball->position.x < CENTER_X)) {
            float distance = lengthVec2(&ballDistance);

            if (distance > 0.0f) {
                if (!isPlayerOutOfFieldX(self, scene))
                    self->velocity.x = maxSpeed * ballDistance.x / distance;
                if (!isPlayerOutOfFieldY(self, scene))
                    self->velocity.y = maxSpeed * ballDistance.y / distance;
            }
            else {
                self->velocity.x = 0.0f;
                self->velocity.y = 0.0f;
            }
        }
        else {
            float distance = lengthVec2(&goalDistance);

            if (self->position.x < CENTER_X) {

                if (scene->ball->possessor == NULL && scene->ball->last_team == 2 && dotProduct(&ballDistance, &scene->ball->velocity) < 0
                    && distanceCalculator(self, scene->ball) <= distanceCalculator(scene->second_team->players[2], scene->ball)
                    && distanceCalculator(self, scene->ball) <= distanceCalculator(scene->second_team->players[3], scene->ball)
                    && distanceCalculator(self, scene->ball) <= distanceCalculator(scene->second_team->players[4], scene->ball)) {

                    self->velocity.x = maxSpeed * ballDistance.x / distanceCalculator(self, scene->ball);
                    self->velocity.y = maxSpeed * ballDistance.y / distanceCalculator(self, scene->ball);
                    }
                else {
                    float clearY = CENTER_Y;
                    Vec2 playerDestination;
                    playerDestination.x = CENTER_X - (PITCH_W / 2 - fabs(scene->ball->position.x - self->position.x)) / 4 - self->position.x;

                    float minDistantFromOpponent;
                    float maxDistantFromOpponent = 0;

                    if (scene->ball->position.y > CENTER_Y) {
                        for (int i = 0; i < (int)PITCH_H / 5; i++) {
                            minDistantFromOpponent = PITCH_W;

                            for (int j = 0; j < PLAYER_COUNT; j++) {
                                Vec2 location;
                                location.x = CENTER_X - PITCH_W / 4;
                                location.y = (float)i + CENTER_Y;

                                if (distanceFromLocationAndOpponentCalculator(location, scene->first_team->players[j]) <= minDistantFromOpponent)
                                    minDistantFromOpponent = distanceFromLocationAndOpponentCalculator(location, scene->first_team->players[j]);


                                if (maxDistantFromOpponent < minDistantFromOpponent) {
                                    maxDistantFromOpponent = minDistantFromOpponent;
                                    clearY = location.y;
                                }
                            }
                        }
                    }
                    else {
                        for (int i = -(int)PITCH_H / 5; i < 0; i++) {
                            minDistantFromOpponent = PITCH_W;

                            for (int j = 0; j < PLAYER_COUNT; j++) {
                                Vec2 location;
                                location.x = CENTER_X - PITCH_W / 4;
                                location.y = (float)i + CENTER_Y;

                                if (distanceFromLocationAndOpponentCalculator(location, scene->first_team->players[j]) <= minDistantFromOpponent)
                                    minDistantFromOpponent = distanceFromLocationAndOpponentCalculator(location, scene->first_team->players[j]);


                                if (maxDistantFromOpponent < minDistantFromOpponent) {
                                    maxDistantFromOpponent = minDistantFromOpponent;
                                    clearY = location.y;
                                }
                            }
                        }
                    }

                    playerDestination.y = clearY - self->position.y;
                    float length = lengthVec2(&playerDestination);

                    if (length > 0.0f) {
                        if (!isPlayerOutOfFieldX(self, scene))
                            self->velocity.x = maxSpeed * playerDestination.x / length;
                        if (!isPlayerOutOfFieldY(self, scene))
                            self->velocity.y = maxSpeed * playerDestination.y / length;
                    }
                    else {
                        self->velocity.x = 0.0f;
                        self->velocity.y = 0.0f;
                    }
                }
            }
            else {
                if (scene->ball->possessor == NULL && scene->ball->last_team == 2 && dotProduct(&ballDistance, &scene->ball->velocity) < 0) {
                    if (distanceCalculator(self, scene->ball) <= distanceCalculator(scene->second_team->players[2], scene->ball)
                    && distanceCalculator(self, scene->ball) <= distanceCalculator(scene->second_team->players[3], scene->ball)
                    && distanceCalculator(self, scene->ball) <= distanceCalculator(scene->second_team->players[4], scene->ball)) {

                        self->velocity.x = maxSpeed * ballDistance.x / distanceCalculator(self, scene->ball);
                        self->velocity.y = maxSpeed * ballDistance.y / distanceCalculator(self, scene->ball);
                    }
                    else {
                        self->velocity.x = -maxSpeed;
                        self->velocity.y = 0.0f;
                    }
                }
                else {
                    self->velocity.x = -maxSpeed;
                    self->velocity.y = 0.0f;
                }
            }
        }
    }

    for (int i = 0; i < 6; i++) {
        struct Player* teammate = (self->team == 2) ? scene->second_team->players[i] : scene->first_team->players[i];
        if (teammate == self)
            continue;

        Vec2 distance;
        distance.x = self->position.x - teammate->position.x;
        distance.y = self->position.y - teammate->position.y;
        float length = lengthVec2(&distance);

        if (length > 0.001f && length < PLAYER_RADIUS * 2.5f) {
            float pushSpeed = (MAX_PLAYER_VELOCITY * self->talents.agility / 10.0f) * 0.5f;
            self->velocity.x += (distance.x / length) * pushSpeed;
            self->velocity.y += (distance.y / length) * pushSpeed;
        }

        Player* opponent = (self->team == 1) ? scene->first_team->players[i] : scene->second_team->players[i];

        distance.x = self->position.x - opponent->position.x;
        distance.y = self->position.y - opponent->position.y;
        length = lengthVec2(&distance);

        if (length > 0.001f && length < PLAYER_RADIUS * 2.5f) {
            float pushForce = (MAX_PLAYER_VELOCITY * self->talents.agility / 10.0f) * 0.5f;
            self->velocity.x += (distance.x / length) * pushForce;
            self->velocity.y += (distance.y / length) * pushForce;
        }
    }

    isPlayerOutOfFieldX(self, scene);
    isPlayerOutOfFieldY(self, scene);

    if (self->velocity.x > maxSpeed)
        self->velocity.x = maxSpeed;
    if (self->velocity.x < -maxSpeed)
        self->velocity.x = -maxSpeed;
    if (self->velocity.y > maxSpeed)
        self->velocity.y = maxSpeed;
    if (self->velocity.y < -maxSpeed)
        self->velocity.y = -maxSpeed;
}
void movement_logic_2_1(struct Player *self, struct Scene *scene) {
    Vec2 ballDistance;
    ballDistance.x = scene->ball->position.x - self->position.x;
    ballDistance.y = scene->ball->position.y - self->position.y;
    float length = lengthVec2(&ballDistance);
    float maxSpeed = MAX_PLAYER_VELOCITY * self->talents.agility / 10;

    if (self->position.x >= SCREEN_WIDTH - PITCH_X - 50.0f) {
        ballDistance.x = CENTER_X + 350 - self->position.x;
        ballDistance.y = CENTER_Y - self->position.y;
        length = lengthVec2(&ballDistance);

        self->velocity.x = maxSpeed * ballDistance.x / length;
        self->velocity.y = maxSpeed * ballDistance.y / length;
    }
    else {
        if (scene->ball->position.x < CENTER_X) {
            float maxX = fmax(scene->second_team->players[2]->position.x, scene->second_team->players[3]->position.x);
            maxX = fmax(maxX, scene->second_team->players[4]->position.x);
            maxX += 20.0f;

            if (scene->ball->position.x < maxX) {
                float xDistanceBall = -(scene->ball->position.x - SCREEN_WIDTH + PITCH_X);
                if (xDistanceBall == 0)
                    xDistanceBall = 0.1f;

                if (fabs(xDistanceBall) < 1.0f)
                    xDistanceBall = 1.0f;

                float ballLineSlope = (scene->ball->position.y - CENTER_Y) / xDistanceBall;

                float targetY = CENTER_Y + (self->position.x - SCREEN_WIDTH + PITCH_X) * ballLineSlope;

                if (targetY < PITCH_Y + PLAYER_RADIUS * 2)
                    targetY = PITCH_Y + PLAYER_RADIUS * 2;
                if (targetY > PITCH_Y + PITCH_H - PLAYER_RADIUS * 2)
                    targetY = PITCH_Y + PITCH_H - PLAYER_RADIUS * 2;

                if (self->position.y < targetY - 1.0f)
                    self->velocity.y = maxSpeed;
                else if (self->position.y > targetY + 1.0f)
                    self->velocity.y = -maxSpeed;
                else
                    self->velocity.y = 0.0f;

                self->velocity.x = 0.0f;
            }
        }
        else {
            float maxX = fmax(scene->second_team->players[2]->position.x, scene->second_team->players[3]->position.x);
            maxX = fmax(maxX, scene->second_team->players[4]->position.x);
            maxX += 20.0f;

            if (scene->ball->position.x < maxX) {
                float xDistanceBall = scene->ball->position.x - SCREEN_WIDTH + PITCH_X;

                if (fabs(xDistanceBall) < 1.0f)
                    xDistanceBall = 1.0f;

                float ballLineSlope = (scene->ball->position.y - CENTER_Y) / xDistanceBall;

                float targetY = CENTER_Y + (self->position.x - SCREEN_WIDTH + PITCH_X) * ballLineSlope;

                if (targetY < PITCH_Y + PLAYER_RADIUS * 2)
                    targetY = PITCH_Y + PLAYER_RADIUS * 2;
                if (targetY > PITCH_Y + PITCH_H - PLAYER_RADIUS * 2)
                    targetY = PITCH_Y + PITCH_H - PLAYER_RADIUS * 2;

                if (self->position.y < targetY - 5.0f)
                    self->velocity.y = maxSpeed;
                else if (self->position.y > targetY + 5.0f)
                    self->velocity.y = -maxSpeed;
                else
                    self->velocity.y = 0.0f;

                if (self->position.x > SCREEN_WIDTH - PITCH_X - 5.0f)
                    self->velocity.x = -maxSpeed * 0.5f;
                else
                    self->velocity.x = 0.0f;

            }
            else {
                if (distanceCalculator(self, scene->ball) < distanceCalculator(scene->second_team->players[2], scene->ball)
                    && distanceCalculator(self, scene->ball) < distanceCalculator(scene->second_team->players[3], scene->ball)
                    && distanceCalculator(self, scene->ball) < distanceCalculator(scene->second_team->players[4], scene->ball)) {

                    if (length > 0.0f) {
                        if (!isPlayerOutOfFieldX(self, scene))
                            self->velocity.x = maxSpeed * ballDistance.x / length;
                        if (!isPlayerOutOfFieldY(self, scene))
                            self->velocity.y = maxSpeed * ballDistance.y / length;
                    }
                    else {
                        self->velocity.x = 0.0f;
                        self->velocity.y = 0.0f;
                    }
                    }
                else {
                    Vec2 baseLocationVector;
                    baseLocationVector.x = scene->ball->position.x - self->position.x;
                    baseLocationVector.y = scene->ball->position.y - self->position.y;

                    float distance = lengthVec2(&baseLocationVector);

                    if (distance > 0.0f) {
                        if (!isPlayerOutOfFieldY(self, scene))
                            self->velocity.x = maxSpeed * baseLocationVector.x / distance;
                        if (!isPlayerOutOfFieldY(self, scene))
                            self->velocity.y = maxSpeed * baseLocationVector.y / distance;
                    }
                    else {
                        self->velocity.x = 0.0f;
                        self->velocity.y = 0.0f;
                    }
                }
            }
        }

        for (int i = 0; i < 6; i++) {
            struct Player* teammate = (self->team == 2) ? scene->second_team->players[i] : scene->first_team->players[i];
            if (teammate == self)
                continue;

            Vec2 distance;
            distance.x = self->position.x - teammate->position.x;
            distance.y = self->position.y - teammate->position.y;
            float length = lengthVec2(&distance);

            if (length > 0.001f && length < PLAYER_RADIUS * 2.5f) {
                float pushSpeed = (MAX_PLAYER_VELOCITY * self->talents.agility / 10.0f) * 0.5f;
                self->velocity.x += (distance.x / length) * pushSpeed;
                self->velocity.y += (distance.y / length) * pushSpeed;
            }

            Player* opponent = (self->team == 1) ? scene->first_team->players[i] : scene->second_team->players[i];

            distance.x = self->position.x - opponent->position.x;
            distance.y = self->position.y - opponent->position.y;
            length = lengthVec2(&distance);

            if (length > 0.001f && length < PLAYER_RADIUS * 2.5f) {
                float pushForce = (MAX_PLAYER_VELOCITY * self->talents.agility / 10.0f) * 0.5f;
                self->velocity.x += (distance.x / length) * pushForce;
                self->velocity.y += (distance.y / length) * pushForce;
            }
        }

        isPlayerOutOfFieldX(self, scene);
    }
    isPlayerOutOfFieldY(self, scene);

    if (self->velocity.x > maxSpeed)
        self->velocity.x = maxSpeed;
    if (self->velocity.x < -maxSpeed)
        self->velocity.x = -maxSpeed;
    if (self->velocity.y > maxSpeed)
        self->velocity.y = maxSpeed;
    if (self->velocity.y < -maxSpeed)
        self->velocity.y = -maxSpeed;
}
void movement_logic_2_2(struct Player *self, struct Scene *scene) {
    float maxSpeed = MAX_PLAYER_VELOCITY * self->talents.agility / 10;
    Vec2 distanceVector;
    float length;

    if (scene->ball->possessor == self) {
        self->velocity.x = -maxSpeed;
        self->velocity.y = 0.0f;
    }
    else {
        if (scene->ball->last_team == 1 || (scene->ball->possessor != NULL && scene->ball->possessor->team == 1)) {
            if (scene->ball->position.x >= CENTER_X) {
                if (distanceCalculator(self, scene->ball) <= distanceCalculator(scene->second_team->players[3], scene->ball)
                    && distanceCalculator(self, scene->ball) <= distanceCalculator(scene->second_team->players[4], scene->ball)) {
                    distanceVector.x = scene->ball->position.x - self->position.x;
                    distanceVector.y = scene->ball->position.y - self->position.y;
                    length = lengthVec2(&distanceVector);

                    if (self->position.x < scene->second_team->players[0]->position.x + PITCH_W / 8) {
                        self->velocity.x = 0.0f;
                        self->velocity.y = 0.0f;
                    }
                    else if (length > 0.0f) {
                        self->velocity.x = maxSpeed * distanceVector.x / length;
                        self->velocity.y = maxSpeed * distanceVector.y / length;
                    }
                    else {
                        self->velocity.x = 0.0f;
                        self->velocity.y = 0.0f;
                    }
                }
                else {
                    Vec2 destination;
                    destination.x = scene->ball->position.x + 100.0f - self->position.x;
                    destination.y = CENTER_Y - 120.0f - self->position.y;
                    float distance = lengthVec2(&destination);

                    for (int i = 0; i < 6; i++) {
                        if (i == 2) continue;
                        float distToTeammate = sqrt(pow(scene->second_team->players[i]->position.x - self->position.x, 2) +
                                                   pow(scene->second_team->players[i]->position.y - self->position.y, 2));
                        if (distToTeammate < PLAYER_RADIUS * 3) {
                            destination.y += (self->position.y > scene->second_team->players[i]->position.y) ? 50.0f : -50.0f;
                        }
                    }

                    if (distance > 0.0f) {
                        if (scene->second_team->players[1]->position.x - self->position.x <= 50) {
                            if (!isPlayerOutOfFieldX(self, scene)) self->velocity.x = -maxSpeed;
                        } else {
                            self->velocity.x = maxSpeed * destination.x / distance;
                        }
                        if (!isPlayerOutOfFieldY(self, scene)) self->velocity.y = maxSpeed * destination.y / distance;
                    }
                    else {
                        self->velocity.x = 0.0f;
                        self->velocity.y = 0.0f;
                    }
                }
            }
            else {
                Vec2 destination;
                destination.x = scene->ball->position.x + 100.0f - self->position.x;
                destination.y = CENTER_Y - 120.0f - self->position.y;
                float distance = lengthVec2(&destination);

                for (int i = 0; i < 6; i++) {
                    if (i == 2) continue;
                    float distToTeammate = sqrt(pow(scene->second_team->players[i]->position.x - self->position.x, 2) +
                                               pow(scene->second_team->players[i]->position.y - self->position.y, 2));
                    if (distToTeammate < PLAYER_RADIUS * 3) {
                        destination.y += (self->position.y > scene->second_team->players[i]->position.y) ? 50.0f : -50.0f;
                    }
                }

                if (distance > 0.0f) {
                    if (scene->second_team->players[1]->position.x - self->position.x <= 50) {
                        if (!isPlayerOutOfFieldX(self, scene)) self->velocity.x = -maxSpeed;
                    } else {
                        self->velocity.x = maxSpeed * destination.x / distance;
                    }
                    if (!isPlayerOutOfFieldY(self, scene)) self->velocity.y = maxSpeed * destination.y / distance;
                }
                else {
                    self->velocity.x = 0.0f;
                    self->velocity.y = 0.0f;
                }
            }
        }
        else {
            if (scene->ball->position.x < CENTER_X - PITCH_W / 3) {
                if (scene->ball->velocity.x <= maxSpeed && scene->ball->velocity.x >= -maxSpeed)
                    self->velocity.x = scene->ball->velocity.x;
                else
                    self->velocity.x = -maxSpeed;
                self->velocity.y = 0.0f;
            }
            else if (scene->ball->possessor == NULL) {
                distanceVector.x = scene->ball->position.x - self->position.x;
                distanceVector.y = scene->ball->position.y - self->position.y;

                if (dotProduct(&distanceVector, &scene->ball->velocity) < 0) {
                    if (distanceCalculator(self, scene->ball) <= distanceCalculator(scene->second_team->players[3], scene->ball)
                    && distanceCalculator(self, scene->ball) <= distanceCalculator(scene->second_team->players[4], scene->ball)) {
                        length = lengthVec2(&distanceVector);

                        if (length > 0.0f) {
                            self->velocity.x = maxSpeed * distanceVector.x / length;
                            self->velocity.y = maxSpeed * distanceVector.y / length;
                        }
                        else {
                            self->velocity.x = 0.0f;
                            self->velocity.y = 0.0f;
                        }
                    }
                    else {
                        Vec2 destination;
                        destination.x = scene->ball->position.x + 100.0f - self->position.x;
                        destination.y = CENTER_Y - 120.0f - self->position.y;
                        float distance = lengthVec2(&destination);

                        for (int i = 0; i < 6; i++) {
                            if (i == 2) continue;
                            float distToTeammate = sqrt(pow(scene->second_team->players[i]->position.x - self->position.x, 2) +
                                                       pow(scene->second_team->players[i]->position.y - self->position.y, 2));
                            if (distToTeammate < PLAYER_RADIUS * 3) {
                                destination.y += (self->position.y > scene->second_team->players[i]->position.y) ? 50.0f : -50.0f;
                            }
                        }

                        if (distance > 0.0f) {
                            if (scene->second_team->players[1]->position.x - self->position.x <= 50) {
                                if (!isPlayerOutOfFieldX(self, scene)) self->velocity.x = -maxSpeed;
                            } else {
                                self->velocity.x = maxSpeed * destination.x / distance;
                            }
                            if (!isPlayerOutOfFieldY(self, scene)) self->velocity.y = maxSpeed * destination.y / distance;
                        }
                        else {
                            self->velocity.x = 0.0f;
                            self->velocity.y = 0.0f;
                        }
                    }
                }
                else {
                    Vec2 destination;
                    destination.x = scene->ball->position.x + 100.0f - self->position.x;
                    destination.y = CENTER_Y - 120.0f - self->position.y;
                    float distance = lengthVec2(&destination);

                    for (int i = 0; i < 6; i++) {
                        if (i == 2) continue;
                        float distToTeammate = sqrt(pow(scene->second_team->players[i]->position.x - self->position.x, 2) +
                                                   pow(scene->second_team->players[i]->position.y - self->position.y, 2));
                        if (distToTeammate < PLAYER_RADIUS * 3) {
                            destination.y += (self->position.y > scene->second_team->players[i]->position.y) ? 50.0f : -50.0f;
                        }
                    }

                    if (distance > 0.0f) {
                        if (scene->second_team->players[1]->position.x - self->position.x <= 50) {
                            if (!isPlayerOutOfFieldX(self, scene)) self->velocity.x = -maxSpeed;
                        } else {
                            self->velocity.x = maxSpeed * destination.x / distance;
                        }
                        if (!isPlayerOutOfFieldY(self, scene)) self->velocity.y = maxSpeed * destination.y / distance;
                    }
                    else {
                        self->velocity.x = 0.0f;
                        self->velocity.y = 0.0f;
                    }
                }
            }
            else {
                Vec2 destination;
                destination.x = scene->ball->position.x + 100.0f - self->position.x;
                destination.y = CENTER_Y - 120.0f - self->position.y;
                float distance = lengthVec2(&destination);

                for (int i = 0; i < 6; i++) {
                    if (i == 2) continue;
                    float distToTeammate = sqrt(pow(scene->second_team->players[i]->position.x - self->position.x, 2) +
                                               pow(scene->second_team->players[i]->position.y - self->position.y, 2));
                    if (distToTeammate < PLAYER_RADIUS * 3) {
                        destination.y += (self->position.y > scene->second_team->players[i]->position.y) ? 50.0f : -50.0f;
                    }
                }

                if (distance > 0.0f) {
                    if (scene->second_team->players[1]->position.x - self->position.x <= 50) {
                        if (!isPlayerOutOfFieldX(self, scene)) self->velocity.x = -maxSpeed;
                    } else {
                        self->velocity.x = maxSpeed * destination.x / distance;
                    }
                    if (!isPlayerOutOfFieldY(self, scene)) self->velocity.y = maxSpeed * destination.y / distance;
                }
                else {
                    self->velocity.x = 0.0f;
                    self->velocity.y = 0.0f;
                }
            }
        }
    }

    for (int i = 0; i < 6; i++) {
        struct Player* teammate = (self->team == 2) ? scene->second_team->players[i] : scene->second_team->players[i];
        if (teammate == self)
            continue;

        Vec2 distance;
        distance.x = self->position.x - teammate->position.x;
        distance.y = self->position.y - teammate->position.y;
        float length = lengthVec2(&distance);

        if (length > 0.001f && length < PLAYER_RADIUS * 2.5f) {
            float pushSpeed = (MAX_PLAYER_VELOCITY * self->talents.agility / 10.0f) * 0.5f;
            self->velocity.x += (distance.x / length) * pushSpeed;
            self->velocity.y += (distance.y / length) * pushSpeed;
        }

        Player* opponent = (self->team == 1) ? scene->first_team->players[i] : scene->second_team->players[i];

        distance.x = self->position.x - opponent->position.x;
        distance.y = self->position.y - opponent->position.y;
        length = lengthVec2(&distance);

        if (length > 0.001f && length < PLAYER_RADIUS * 2.5f) {
            float pushForce = (MAX_PLAYER_VELOCITY * self->talents.agility / 10.0f) * 0.5f;
            self->velocity.x += (distance.x / length) * pushForce;
            self->velocity.y += (distance.y / length) * pushForce;
        }
    }

    isPlayerOutOfFieldX(self, scene);
    isPlayerOutOfFieldY(self, scene);

    if (self->velocity.x > maxSpeed)
        self->velocity.x = maxSpeed;
    if (self->velocity.x < -maxSpeed)
        self->velocity.x = -maxSpeed;
    if (self->velocity.y > maxSpeed)
        self->velocity.y = maxSpeed;
    if (self->velocity.y < -maxSpeed)
        self->velocity.y = -maxSpeed;
}
void movement_logic_2_3(struct Player *self, struct Scene *scene) {
    float maxSpeed = MAX_PLAYER_VELOCITY * self->talents.agility / 10;
    Vec2 distanceVector;
    float length;

    if (scene->ball->possessor == self) {
        self->velocity.x = -maxSpeed;
        self->velocity.y = 0.0f;
    }
    else {
        if (scene->ball->last_team == 1 || (scene->ball->possessor != NULL && scene->ball->possessor->team == 1)) {
            if (scene->ball->position.x >= CENTER_X) {
                if (distanceCalculator(self, scene->ball) <= distanceCalculator(scene->second_team->players[2], scene->ball)
                    && distanceCalculator(self, scene->ball) <= distanceCalculator(scene->second_team->players[4], scene->ball)) {
                    distanceVector.x = scene->ball->position.x - self->position.x;
                    distanceVector.y = scene->ball->position.y - self->position.y;
                    length = lengthVec2(&distanceVector);

                    if (self->position.x < scene->second_team->players[0]->position.x + PITCH_W / 8) {
                        self->velocity.x = 0.0f;
                        self->velocity.y = 0.0f;
                    }
                    else if (length > 0.0f) {
                        self->velocity.x = maxSpeed * distanceVector.x / length;
                        self->velocity.y = maxSpeed * distanceVector.y / length;
                    }
                    else {
                        self->velocity.x = 0.0f;
                        self->velocity.y = 0.0f;
                    }
                }
                else {
                    Vec2 destination;
                    destination.x = scene->ball->position.x + 100.0f - self->position.x;
                    destination.y = CENTER_Y - self->position.y;
                    float distance = lengthVec2(&destination);

                    if (distance > 0.0f) {
                        if (scene->second_team->players[1]->position.x - self->position.x <= 50) {
                            if (!isPlayerOutOfFieldX(self, scene)) self->velocity.x = -maxSpeed;
                        } else {
                            self->velocity.x = maxSpeed * destination.x / distance;
                        }
                        if (!isPlayerOutOfFieldY(self, scene)) self->velocity.y = maxSpeed * destination.y / distance;
                    }
                    else {
                        self->velocity.x = 0.0f;
                        self->velocity.y = 0.0f;
                    }
                }
            }
            else {
                Vec2 destination;
                destination.x = scene->ball->position.x + 100.0f - self->position.x;
                destination.y = CENTER_Y - self->position.y;
                float distance = lengthVec2(&destination);

                if (distance > 0.0f) {
                    if (scene->second_team->players[1]->position.x - self->position.x <= 50) {
                        if (!isPlayerOutOfFieldX(self, scene))
                            self->velocity.x = -maxSpeed;
                    } else {
                        self->velocity.x = maxSpeed * destination.x / distance;
                    }
                    if (!isPlayerOutOfFieldY(self, scene)) self->velocity.y = maxSpeed * destination.y / distance;
                }
                else {
                    self->velocity.x = 0.0f;
                    self->velocity.y = 0.0f;
                }
            }
        }
        else {
            if (scene->ball->position.x < CENTER_X - PITCH_W / 3) {
                distanceVector.x = scene->ball->position.x - self->position.x;
                distanceVector.y = scene->ball->position.y - self->position.y;

                if (dotProduct(&distanceVector, &scene->ball->velocity) < 0) {
                    if (distanceCalculator(self, scene->ball) <= distanceCalculator(scene->second_team->players[2], scene->ball)
                    && distanceCalculator(self, scene->ball) <= distanceCalculator(scene->second_team->players[4], scene->ball)) {
                        length = lengthVec2(&distanceVector);

                        if (length > 0.0f) {
                            self->velocity.x = maxSpeed * distanceVector.x / length;
                            self->velocity.y = maxSpeed * distanceVector.y / length;
                        }
                        else {
                            self->velocity.x = 0.0f;
                            self->velocity.y = 0.0f;
                        }
                    }
                }
                else {
                    if (scene->ball->velocity.x <= maxSpeed && scene->ball->velocity.x >= -maxSpeed)
                        self->velocity.x = scene->ball->velocity.x;
                    else
                        self->velocity.x = (scene->ball->velocity.x < 0) ? -maxSpeed : maxSpeed;

                    self->velocity.y = 0.0f;
                }
            }
            else if (scene->ball->possessor == NULL) {
                distanceVector.x = scene->ball->position.x - self->position.x;
                distanceVector.y = scene->ball->position.y - self->position.y;

                if (dotProduct(&distanceVector, &scene->ball->velocity) < 0) {
                    if (distanceCalculator(self, scene->ball) <= distanceCalculator(scene->second_team->players[2], scene->ball)
                    && distanceCalculator(self, scene->ball) <= distanceCalculator(scene->second_team->players[4], scene->ball)) {
                        length = lengthVec2(&distanceVector);

                        if (length > 0.0f) {
                            self->velocity.x = maxSpeed * distanceVector.x / length;
                            self->velocity.y = maxSpeed * distanceVector.y / length;
                        }
                        else {
                            self->velocity.x = 0.0f;
                            self->velocity.y = 0.0f;
                        }
                    }
                    else {
                        Vec2 destination;
                        destination.x = scene->ball->position.x + 100.0f - self->position.x;
                        destination.y = CENTER_Y - self->position.y;
                        float distance = lengthVec2(&destination);

                        if (distance > 0.0f) {
                            if (scene->second_team->players[1]->position.x - self->position.x <= 50) {
                                if (!isPlayerOutOfFieldX(self, scene)) self->velocity.x = -maxSpeed;
                            } else {
                                self->velocity.x = maxSpeed * destination.x / distance;
                            }
                            if (!isPlayerOutOfFieldY(self, scene)) self->velocity.y = maxSpeed * destination.y / distance;
                        }
                        else {
                            self->velocity.x = 0.0f;
                            self->velocity.y = 0.0f;
                        }
                    }
                }
                else {
                    Vec2 destination;
                    destination.x = scene->ball->position.x + 100.0f - self->position.x;
                    destination.y = CENTER_Y - self->position.y;
                    float distance = lengthVec2(&destination);

                    if (distance > 0.0f) {
                        if (scene->second_team->players[1]->position.x - self->position.x <= 50) {
                            if (!isPlayerOutOfFieldX(self, scene)) self->velocity.x = -maxSpeed;
                        } else {
                            self->velocity.x = maxSpeed * destination.x / distance;
                        }
                        if (!isPlayerOutOfFieldY(self, scene)) self->velocity.y = maxSpeed * destination.y / distance;
                    }
                    else {
                        self->velocity.x = 0.0f;
                        self->velocity.y = 0.0f;
                    }
                }
            }
            else {
                Vec2 destination;
                destination.x = scene->ball->position.x + 100.0f - self->position.x;
                destination.y = CENTER_Y - self->position.y;
                float distance = lengthVec2(&destination);

                if (distance > 0.0f) {
                    if (scene->second_team->players[1]->position.x - self->position.x <= 50) {
                        if (!isPlayerOutOfFieldX(self, scene)) self->velocity.x = -maxSpeed;
                    } else {
                        self->velocity.x = maxSpeed * destination.x / distance;
                    }
                    if (!isPlayerOutOfFieldY(self, scene)) self->velocity.y = maxSpeed * destination.y / distance;
                }
                else {
                    self->velocity.x = 0.0f;
                    self->velocity.y = 0.0f;
                }
            }
        }
    }


    for (int i = 0; i < 6; i++) {
        struct Player* teammate = (self->team == 2) ? scene->second_team->players[i] : scene->first_team->players[i];
        if (teammate == self)
            continue;

        Vec2 distance;
        distance.x = self->position.x - teammate->position.x;
        distance.y = self->position.y - teammate->position.y;
        float length = lengthVec2(&distance);

        if (length > 0.001f && length < PLAYER_RADIUS * 2.5f) {
            float pushSpeed = (MAX_PLAYER_VELOCITY * self->talents.agility / 10.0f) * 0.5f;
            self->velocity.x += (distance.x / length) * pushSpeed;
            self->velocity.y += (distance.y / length) * pushSpeed;
        }

        Player* opponent = (self->team == 1) ? scene->first_team->players[i] : scene->second_team->players[i];

        distance.x = self->position.x - opponent->position.x;
        distance.y = self->position.y - opponent->position.y;
        length = lengthVec2(&distance);

        if (length > 0.001f && length < PLAYER_RADIUS * 2.5f) {
            float pushForce = (MAX_PLAYER_VELOCITY * self->talents.agility / 10.0f) * 0.5f;
            self->velocity.x += (distance.x / length) * pushForce;
            self->velocity.y += (distance.y / length) * pushForce;
        }
    }

    isPlayerOutOfFieldX(self, scene);
    isPlayerOutOfFieldY(self, scene);

    if (self->velocity.x > maxSpeed)
        self->velocity.x = maxSpeed;
    if (self->velocity.x < -maxSpeed)
        self->velocity.x = -maxSpeed;
    if (self->velocity.y > maxSpeed)
        self->velocity.y = maxSpeed;
    if (self->velocity.y < -maxSpeed)
        self->velocity.y = -maxSpeed;
}
void movement_logic_2_4(struct Player *self, struct Scene *scene) {
    float maxSpeed = MAX_PLAYER_VELOCITY * self->talents.agility / 10;
    Vec2 distanceVector;
    float length;

    if (scene->ball->possessor == self) {
        self->velocity.x = -maxSpeed;
        self->velocity.y = 0.0f;
    }
    else {
        if (scene->ball->last_team == 1 || (scene->ball->possessor != NULL && scene->ball->possessor->team == 1)) {
            if (scene->ball->position.x >= CENTER_X) {
                if (distanceCalculator(self, scene->ball) <= distanceCalculator(scene->second_team->players[2], scene->ball)
                    && distanceCalculator(self, scene->ball) <= distanceCalculator(scene->second_team->players[3], scene->ball)) {
                    distanceVector.x = scene->ball->position.x - self->position.x;
                    distanceVector.y = scene->ball->position.y - self->position.y;
                    length = lengthVec2(&distanceVector);

                    if (self->position.x < scene->second_team->players[0]->position.x + PITCH_W / 8) {
                        self->velocity.x = 0.0f;
                        self->velocity.y = 0.0f;
                    }
                    else if (length > 0.0f) {
                        self->velocity.x = maxSpeed * distanceVector.x / length;
                        self->velocity.y = maxSpeed * distanceVector.y / length;
                    }
                    else {
                        self->velocity.x = 0.0f;
                        self->velocity.y = 0.0f;
                    }
                }
                else {
                    Vec2 destination;
                    destination.x = scene->ball->position.x + 100.0f - self->position.x;
                    destination.y = CENTER_Y + 120.0f - self->position.y;
                    float distance = lengthVec2(&destination);

                    for (int i = 0; i < 6; i++) {
                        if (i == 4) continue;
                        float distToTeammate = sqrt(pow(scene->second_team->players[i]->position.x - self->position.x, 2) +
                                                   pow(scene->second_team->players[i]->position.y - self->position.y, 2));
                        if (distToTeammate < PLAYER_RADIUS * 3) {
                            destination.y += (self->position.y > scene->second_team->players[i]->position.y) ? 50.0f : -50.0f;
                        }
                    }

                    if (distance > 0.0f) {
                        if (scene->second_team->players[1]->position.x - self->position.x <= 50) {
                            if (!isPlayerOutOfFieldX(self, scene)) self->velocity.x = -maxSpeed;
                        } else {
                            self->velocity.x = maxSpeed * destination.x / distance;
                        }
                        if (!isPlayerOutOfFieldY(self, scene)) self->velocity.y = maxSpeed * destination.y / distance;
                    }
                    else {
                        self->velocity.x = 0.0f;
                        self->velocity.y = 0.0f;
                    }
                }
            }
            else {
                Vec2 destination;
                destination.x = scene->ball->position.x + 100.0f - self->position.x;
                destination.y = CENTER_Y + 120.0f - self->position.y;
                float distance = lengthVec2(&destination);

                for (int i = 0; i < 6; i++) {
                    if (i == 4) continue;
                    float distToTeammate = sqrt(pow(scene->second_team->players[i]->position.x - self->position.x, 2) +
                                               pow(scene->second_team->players[i]->position.y - self->position.y, 2));
                    if (distToTeammate < PLAYER_RADIUS * 3) {
                        destination.y += (self->position.y > scene->second_team->players[i]->position.y) ? 50.0f : -50.0f;
                    }
                }

                if (distance > 0.0f) {
                    if (scene->second_team->players[1]->position.x - self->position.x <= 50) {
                        if (!isPlayerOutOfFieldX(self, scene)) self->velocity.x = -maxSpeed;
                    } else {
                        self->velocity.x = maxSpeed * destination.x / distance;
                    }
                    if (!isPlayerOutOfFieldY(self, scene)) self->velocity.y = maxSpeed * destination.y / distance;
                }
                else {
                    self->velocity.x = 0.0f;
                    self->velocity.y = 0.0f;
                }
            }
        }
        else {
            if (scene->ball->position.x < CENTER_X - PITCH_W / 3) {
                if (scene->ball->velocity.x <= maxSpeed && scene->ball->velocity.x >= -maxSpeed)
                    self->velocity.x = scene->ball->velocity.x;
                else
                    self->velocity.x = -maxSpeed;
                self->velocity.y = 0.0f;
            }
            else if (scene->ball->possessor == NULL) {
                distanceVector.x = scene->ball->position.x - self->position.x;
                distanceVector.y = scene->ball->position.y - self->position.y;

                if (dotProduct(&distanceVector, &scene->ball->velocity) < 0) {
                    if (distanceCalculator(self, scene->ball) <= distanceCalculator(scene->second_team->players[2], scene->ball)
                    && distanceCalculator(self, scene->ball) <= distanceCalculator(scene->second_team->players[3], scene->ball)) {
                        length = lengthVec2(&distanceVector);

                        if (length > 0.0f) {
                            self->velocity.x = maxSpeed * distanceVector.x / length;
                            self->velocity.y = maxSpeed * distanceVector.y / length;
                        }
                        else {
                            self->velocity.x = 0.0f;
                            self->velocity.y = 0.0f;
                        }
                    }
                    else {
                        Vec2 destination;
                        destination.x = scene->ball->position.x + 100.0f - self->position.x;
                        destination.y = CENTER_Y + 120.0f - self->position.y;
                        float distance = lengthVec2(&destination);

                        for (int i = 0; i < 6; i++) {
                            if (i == 4) continue;
                            float distToTeammate = sqrt(pow(scene->second_team->players[i]->position.x - self->position.x, 2) +
                                                       pow(scene->second_team->players[i]->position.y - self->position.y, 2));
                            if (distToTeammate < PLAYER_RADIUS * 3) {
                                destination.y += (self->position.y > scene->second_team->players[i]->position.y) ? 50.0f : -50.0f;
                            }
                        }

                        if (distance > 0.0f) {
                            if (scene->second_team->players[1]->position.x - self->position.x <= 50) {
                                if (!isPlayerOutOfFieldX(self, scene)) self->velocity.x = -maxSpeed;
                            } else {
                                self->velocity.x = maxSpeed * destination.x / distance;
                            }
                            if (!isPlayerOutOfFieldY(self, scene)) self->velocity.y = maxSpeed * destination.y / distance;
                        }
                        else {
                            self->velocity.x = 0.0f;
                            self->velocity.y = 0.0f;
                        }
                    }
                }
                else {
                    Vec2 destination;
                    destination.x = scene->ball->position.x + 100.0f - self->position.x;
                    destination.y = CENTER_Y + 120.0f - self->position.y;
                    float distance = lengthVec2(&destination);

                    for (int i = 0; i < 6; i++) {
                        if (i == 4) continue;
                        float distToTeammate = sqrt(pow(scene->second_team->players[i]->position.x - self->position.x, 2) +
                                                   pow(scene->second_team->players[i]->position.y - self->position.y, 2));
                        if (distToTeammate < PLAYER_RADIUS * 3) {
                            destination.y += (self->position.y > scene->second_team->players[i]->position.y) ? 50.0f : -50.0f;
                        }
                    }

                    if (distance > 0.0f) {
                        if (scene->second_team->players[1]->position.x - self->position.x <= 50) {
                            if (!isPlayerOutOfFieldX(self, scene)) self->velocity.x = -maxSpeed;
                        } else {
                            self->velocity.x = maxSpeed * destination.x / distance;
                        }
                        if (!isPlayerOutOfFieldY(self, scene)) self->velocity.y = maxSpeed * destination.y / distance;
                    }
                    else {
                        self->velocity.x = 0.0f;
                        self->velocity.y = 0.0f;
                    }
                }
            }
            else {
                Vec2 destination;
                destination.x = scene->ball->position.x + 100.0f - self->position.x;
                destination.y = CENTER_Y + 120.0f - self->position.y;
                float distance = lengthVec2(&destination);

                for (int i = 0; i < 6; i++) {
                    if (i == 4) continue;
                    float distToTeammate = sqrt(pow(scene->second_team->players[i]->position.x - self->position.x, 2) +
                                               pow(scene->second_team->players[i]->position.y - self->position.y, 2));
                    if (distToTeammate < PLAYER_RADIUS * 3) {
                        destination.y += (self->position.y > scene->second_team->players[i]->position.y) ? 50.0f : -50.0f;
                    }
                }

                if (distance > 0.0f) {
                    if (scene->second_team->players[1]->position.x - self->position.x <= 50) {
                        if (!isPlayerOutOfFieldX(self, scene)) self->velocity.x = -maxSpeed;
                    } else {
                        self->velocity.x = maxSpeed * destination.x / distance;
                    }
                    if (!isPlayerOutOfFieldY(self, scene)) self->velocity.y = maxSpeed * destination.y / distance;
                }
                else {
                    self->velocity.x = 0.0f;
                    self->velocity.y = 0.0f;
                }
            }
        }
    }


    for (int i = 0; i < 6; i++) {
        struct Player* teammate = (self->team == 2) ? scene->second_team->players[i] : scene->first_team->players[i];
        if (teammate == self)
            continue;

        Vec2 distance;
        distance.x = self->position.x - teammate->position.x;
        distance.y = self->position.y - teammate->position.y;
        float length = lengthVec2(&distance);

        if (length > 0.001f && length < PLAYER_RADIUS * 2.5f) {
            float pushSpeed = (MAX_PLAYER_VELOCITY * self->talents.agility / 10.0f) * 0.5f;
            self->velocity.x += (distance.x / length) * pushSpeed;
            self->velocity.y += (distance.y / length) * pushSpeed;
        }

        Player* opponent = (self->team == 1) ? scene->first_team->players[i] : scene->second_team->players[i];

        distance.x = self->position.x - opponent->position.x;
        distance.y = self->position.y - opponent->position.y;
        length = lengthVec2(&distance);

        if (length > 0.001f && length < PLAYER_RADIUS * 2.5f) {
            float pushForce = (MAX_PLAYER_VELOCITY * self->talents.agility / 10.0f) * 0.5f;
            self->velocity.x += (distance.x / length) * pushForce;
            self->velocity.y += (distance.y / length) * pushForce;
        }
    }

    isPlayerOutOfFieldX(self, scene);
    isPlayerOutOfFieldY(self, scene);

    if (self->velocity.x > maxSpeed)
        self->velocity.x = maxSpeed;
    if (self->velocity.x < -maxSpeed)
        self->velocity.x = -maxSpeed;
    if (self->velocity.y > maxSpeed)
        self->velocity.y = maxSpeed;
    if (self->velocity.y < -maxSpeed)
        self->velocity.y = -maxSpeed;
}
void movement_logic_2_5(struct Player *self, struct Scene *scene) {
    float maxSpeed = MAX_PLAYER_VELOCITY * self->talents.agility / 10;
    float goalKeeperSpeedLimiter = 0.8f;
    float boxWidth = 80.0f, boxHeight = 200.0f;
    float length;
    int toMove = 1;

    float finalXVelocity, finalYVelocity;

    Vec2 distanceVector;
    distanceVector.x = scene->ball->position.x - self->position.x;
    distanceVector.y = scene->ball->position.y - self->position.y;
    length = lengthVec2(&distanceVector);

    if (length == 0.0f) {
        self->velocity.x = 0.0f;
        self->velocity.y = 0.0f;
        return;
    }

    finalXVelocity = maxSpeed * distanceVector.x / length;
    finalYVelocity = maxSpeed * distanceVector.y / length;

    if ((self->position.y >= CENTER_Y + boxHeight / 4 && finalYVelocity > 0 )
            || (self->position.y <= CENTER_Y - boxHeight / 4 && finalYVelocity < 0))
        finalYVelocity = 0.0f;

    if ((self->position.x <= SCREEN_WIDTH - PITCH_X + boxWidth / 2 && finalXVelocity < 0)
            || (self->position.x >= SCREEN_WIDTH - PITCH_X && finalXVelocity > 0))
        finalXVelocity = 0.0f;

    if (scene->ball->position.x > CENTER_X) {
        finalXVelocity *= goalKeeperSpeedLimiter;
        finalYVelocity *= goalKeeperSpeedLimiter;
    }

    self->velocity.x = finalXVelocity;
    self->velocity.y = finalYVelocity;

    isPlayerOutOfFieldX(self, scene);
    isPlayerOutOfFieldY(self, scene);

    if (self->velocity.x > maxSpeed)
        self->velocity.x = maxSpeed;
    if (self->velocity.x < -maxSpeed)
        self->velocity.x = -maxSpeed;
    if (self->velocity.y > maxSpeed)
        self->velocity.y = maxSpeed;
    if (self->velocity.y < -maxSpeed)
        self->velocity.y = -maxSpeed;
}

/* Team 1 shooting logic */
void shooting_logic_1_0(struct Player *self, struct Scene *scene) {
    float maxShotSpeed = MAX_BALL_VELOCITY * self->talents.shooting / 10;
    float boxHeight = 120.0f;
    struct Vec2 distanceFromGoal;

    int isKickoff = (scene->ball->position.x == CENTER_X
        && scene->ball->position.y == CENTER_Y
        && scene->ball->velocity.x == 0.0f
        && scene->ball->velocity.y == 0.0f);

    if (isKickoff) {
        struct Vec2 distanceFromMidfielder;
        distanceFromMidfielder.x = scene->first_team->players[4]->position.x - self->position.x;
        distanceFromMidfielder.y = scene->first_team->players[4]->position.y - self->position.y;
        float length = lengthVec2(&distanceFromMidfielder);

        scene->ball->velocity.x = maxShotSpeed  * distanceFromMidfielder.x / length;
        scene->ball->velocity.y = maxShotSpeed  * distanceFromMidfielder.y / length;
    }
    else {
        Vec2 targetPose;

        float lowerPostY = CENTER_Y - boxHeight / 2 + 20.0f;
        float goalX = SCREEN_WIDTH - PITCH_X;
        float length;

        int isClear;
        int cutCounts = 20;
        float cutSize = boxHeight / (float)cutCounts;

        while (cutCounts--) {
            targetPose.x = goalX;
            targetPose.y = lowerPostY + cutSize * (float)(20 - cutCounts);

            distanceFromGoal.x = targetPose.x - self->position.x;
            distanceFromGoal.y = targetPose.y - self->position.y;
            length = lengthVec2(&distanceFromGoal);

            isClear = 1;
            for (int i = 0; i < 6; i++) {
                if (distanceFormShootingLineLocation(self, &targetPose, scene->second_team->players[i]) <= PLAYER_RADIUS
                    && isOpponentOnTheLocationWay(self, &targetPose, scene->second_team->players[i])) {
                    isClear = 0;
                    break;
                }
            }

            if (isClear) {
                scene->ball->velocity.x = maxShotSpeed * distanceFromGoal.x / length;
                scene->ball->velocity.y = maxShotSpeed * distanceFromGoal.y / length;
                break;
            }
        }

        if (!isClear) {
            distanceFromGoal.x = SCREEN_WIDTH - PITCH_X - self->position.x;
            distanceFromGoal.y = CENTER_Y - self->position.y;
            length = lengthVec2(&distanceFromGoal);

            scene->ball->velocity.x = maxShotSpeed * distanceFromGoal.x / length;
            scene->ball->velocity.y = maxShotSpeed * distanceFromGoal.y / length;
        }
    }
}
void shooting_logic_1_1(struct Player *self, struct Scene *scene) {
    float maxShootSpeed = MAX_BALL_VELOCITY * self->talents.shooting / 10;
    Vec2 targetPlayerVector;
    float distance = 0.0f;

    int isClear = 0;
    for (int i = 2; i < 5; i++) {
        isClear = 1;

        for (int j = 0; j < 6; j++) {
            if (distanceFormShootingLine(self, scene->first_team->players[i], scene->second_team->players[j]) <= PLAYER_RADIUS
                && isOpponentOnTheWay(self, scene->first_team->players[i], scene->second_team->players[j])) {
                isClear = 0;
                break;
            }
        }

        if (isClear) {
            targetPlayerVector.x = scene->first_team->players[i]->position.x - self->position.x;
            targetPlayerVector.y = scene->first_team->players[i]->position.y - self->position.y;
            distance = lengthVec2(&targetPlayerVector);
            break;
        }
    }

    if (!isClear) {
        targetPlayerVector.x = scene->first_team->players[5]->position.x - self->position.x;
        targetPlayerVector.y = scene->first_team->players[5]->position.y - self->position.y;
        distance = lengthVec2(&targetPlayerVector);
    }

    if (distance > 0.0f) {
        scene->ball->velocity.x = maxShootSpeed * targetPlayerVector.x / distance;
        scene->ball->velocity.y = maxShootSpeed * targetPlayerVector.y / distance;
    }
    else {
        scene->ball->velocity.x = 0.0f;
        scene->ball->velocity.y = 0.0f;
    }
}
void shooting_logic_1_2(struct Player *self, struct Scene *scene) {
    int isClear = 1;
    int clearTeammate = 5;
    int isThePlayerFurther;
    float maxSpeed = MAX_BALL_VELOCITY * self->talents.shooting / 10;
    float maxShootSpeed = MAX_BALL_VELOCITY * self->talents.shooting / 10;

    Vec2 goalCenter;
    goalCenter.x = SCREEN_WIDTH - PITCH_X;
    goalCenter.y = CENTER_Y;

    bool clearShot = true;
    for (int j = 0; j < PLAYER_COUNT; j++) {
        if (distanceFormShootingLineLocation(self, &goalCenter, scene->second_team->players[j]) < PLAYER_RADIUS * 1.5f
            && isOpponentOnTheLocationWay(self, &goalCenter, scene->second_team->players[j])) {
            clearShot = false;
            break;
        }
    }

    if (clearShot && self->position.x > CENTER_X + PITCH_W / 2) {
        Vec2 goalDistance;
        goalDistance.x = goalCenter.x - self->position.x;
        goalDistance.y = goalCenter.y - self->position.y;
        float length = lengthVec2(&goalDistance);

        scene->ball->velocity.x = maxShootSpeed * goalDistance.x / length;
        scene->ball->velocity.y = maxShootSpeed * goalDistance.y / length;
    }
    else {
        for (int i = 0; i < 5; i++) {
            if (i == 2)
                continue;
            isClear = 1;
            for (int j = 0; j < 6; j++) {
                if (distanceFormShootingLine(self, scene->first_team->players[i], scene->second_team->players[j]) <= PLAYER_RADIUS
                    && isOpponentOnTheWay(self, scene->first_team->players[i], scene->second_team->players[j])) {
                    isClear = 0;
                    break;
                    }
            }

            isThePlayerFurther = scene->first_team->players[i]->position.x > self->position.x;

            if (isClear && isThePlayerFurther) {
                clearTeammate = i;
                break;
            }
        }

        struct Vec2 targetDistance;
        float distance;


        targetDistance.x = scene->first_team->players[clearTeammate]->position.x - self->position.x;
        targetDistance.y = scene->first_team->players[clearTeammate]->position.y - self->position.y;
        distance = lengthVec2(&targetDistance);

        if (distance > 0.0f) {
            scene->ball->velocity.x = maxSpeed * targetDistance.x / distance;
            scene->ball->velocity.y = maxSpeed * targetDistance.y / distance;
        }
        else {
            scene->ball->velocity.x = 0.0f;
            scene->ball->velocity.y = 0.0f;
        }
    }
}
void shooting_logic_1_3(struct Player *self, struct Scene *scene) {
    int isClear = 1;
    int clearTeammate = 5;
    int isThePlayerFurther;
    float maxSpeed = MAX_BALL_VELOCITY * self->talents.shooting / 10;
    float maxShootSpeed = MAX_BALL_VELOCITY * self->talents.shooting / 10;

    Vec2 goalCenter;
    goalCenter.x = SCREEN_WIDTH - PITCH_X;
    goalCenter.y = CENTER_Y;

    bool clearShot = true;
    for (int j = 0; j < PLAYER_COUNT; j++) {
        if (distanceFormShootingLineLocation(self, &goalCenter, scene->second_team->players[j]) < PLAYER_RADIUS * 1.5f
            && isOpponentOnTheLocationWay(self, &goalCenter, scene->second_team->players[j])) {
            clearShot = false;
            break;
        }
    }

    if (clearShot && self->position.x > CENTER_X + PITCH_W / 2) {
        Vec2 goalDistance;
        goalDistance.x = goalCenter.x - self->position.x;
        goalDistance.y = goalCenter.y - self->position.y;
        float length = lengthVec2(&goalDistance);

        scene->ball->velocity.x = maxShootSpeed * goalDistance.x / length;
        scene->ball->velocity.y = maxShootSpeed * goalDistance.y / length;
    }
    else {
        for (int i = 0; i < 5; i++) {
            if (i == 3)
                continue;
            isClear = 1;
            for (int j = 0; j < 6; j++) {
                if (distanceFormShootingLine(self, scene->first_team->players[i], scene->second_team->players[j]) <= PLAYER_RADIUS
                    && isOpponentOnTheWay(self, scene->first_team->players[i], scene->second_team->players[j])) {
                    isClear = 0;
                    break;
                    }
            }

            isThePlayerFurther = scene->first_team->players[i]->position.x > self->position.x;

            if (isClear && isThePlayerFurther) {
                clearTeammate = i;
                break;
            }
        }

        struct Vec2 targetDistance;
        float distance;


        targetDistance.x = scene->first_team->players[clearTeammate]->position.x - self->position.x;
        targetDistance.y = scene->first_team->players[clearTeammate]->position.y - self->position.y;
        distance = lengthVec2(&targetDistance);

        if (distance > 0.0f) {
            scene->ball->velocity.x = maxSpeed * targetDistance.x / distance;
            scene->ball->velocity.y = maxSpeed * targetDistance.y / distance;
        }
        else {
            scene->ball->velocity.x = 0.0f;
            scene->ball->velocity.y = 0.0f;
        }
    }
}
void shooting_logic_1_4(struct Player *self, struct Scene *scene) {
    int isClear = 1;
    int clearTeammate = 5;
    int isThePlayerFurther;
    float maxSpeed = MAX_BALL_VELOCITY * self->talents.shooting / 10;
    float maxShootSpeed = MAX_BALL_VELOCITY * self->talents.shooting / 10;

    Vec2 goalCenter;
    goalCenter.x = SCREEN_WIDTH - PITCH_X;
    goalCenter.y = CENTER_Y;

    bool clearShot = true;
    for (int j = 0; j < PLAYER_COUNT; j++) {
        if (distanceFormShootingLineLocation(self, &goalCenter, scene->second_team->players[j]) < PLAYER_RADIUS * 1.5f
            && isOpponentOnTheLocationWay(self, &goalCenter, scene->second_team->players[j])) {
            clearShot = false;
            break;
        }
    }

    if (clearShot && self->position.x > CENTER_X + PITCH_W / 2) {
        Vec2 goalDistance;
        goalDistance.x = goalCenter.x - self->position.x;
        goalDistance.y = goalCenter.y - self->position.y;
        float length = lengthVec2(&goalDistance);

        scene->ball->velocity.x = maxShootSpeed * goalDistance.x / length;
        scene->ball->velocity.y = maxShootSpeed * goalDistance.y / length;
    }
    else {
        for (int i = 0; i < 5; i++) {
            if (i == 4)
                continue;
            isClear = 1;
            for (int j = 0; j < 6; j++) {
                if (distanceFormShootingLine(self, scene->first_team->players[i], scene->second_team->players[j]) <= PLAYER_RADIUS
                    && isOpponentOnTheWay(self, scene->first_team->players[i], scene->second_team->players[j])) {
                    isClear = 0;
                    break;
                    }
            }

            isThePlayerFurther = scene->first_team->players[i]->position.x > self->position.x;

            if (isClear && isThePlayerFurther) {
                clearTeammate = i;
                break;
            }
        }

        struct Vec2 targetDistance;
        float distance;


        targetDistance.x = scene->first_team->players[clearTeammate]->position.x - self->position.x;
        targetDistance.y = scene->first_team->players[clearTeammate]->position.y - self->position.y;
        distance = lengthVec2(&targetDistance);

        if (distance > 0.0f) {
            scene->ball->velocity.x = maxSpeed * targetDistance.x / distance;
            scene->ball->velocity.y = maxSpeed * targetDistance.y / distance;
        }
        else {
            scene->ball->velocity.x = 0.0f;
            scene->ball->velocity.y = 0.0f;
        }
    }
}
void shooting_logic_1_5(struct Player *self, struct Scene *scene) {
    float maxSpeed = MAX_BALL_VELOCITY * self->talents.shooting / 10;

    int isClear;
    Vec2 targetDistance;

    for (int i = 0; i < 5; i++) {
        if (i == 1 || i == 3)
            continue;
        isClear = 1;
        for (int j = 0; j < 6; j++) {
            if (distanceFormShootingLine(self, scene->first_team->players[i], scene->second_team->players[j]) <= PLAYER_RADIUS
                && isOpponentOnTheWay(self, scene->first_team->players[i], scene->second_team->players[j])) {
                isClear = 0;
                break;
                }
        }

        if (isClear) {
            targetDistance.x = scene->first_team->players[i]->position.x - self->position.x;
            targetDistance.y = scene->first_team->players[i]->position.y - self->position.y;
            float length = lengthVec2(&targetDistance);

            scene->ball->velocity.x = maxSpeed * targetDistance.x / length;
            scene->ball->velocity.y = maxSpeed * targetDistance.y / length;
            break;
        }
    }

    if (!isClear) {
        targetDistance.x = CENTER_X - self->position.x;
        targetDistance.y = PITCH_Y + PITCH_H - self->position.y;
        float length = lengthVec2(&targetDistance);

        scene->ball->velocity.x = maxSpeed * targetDistance.x / length;
        scene->ball->velocity.y = maxSpeed * targetDistance.y / length;
    }
}

/* Team 2 shooting logic */
void shooting_logic_2_0(struct Player *self, struct Scene *scene) {
    float maxShotSpeed = MAX_BALL_VELOCITY * self->talents.shooting / 10;
    float goalHeight = 120.0f;
    struct Vec2 distanceFromGoal;

    int isKickoff = (scene->ball->position.x == CENTER_X
        && scene->ball->position.y == CENTER_Y
        && scene->ball->velocity.x == 0.0f
        && scene->ball->velocity.y == 0.0f);

    if (isKickoff) {
        struct Vec2 distanceFromMidfielder;
        distanceFromMidfielder.x = scene->second_team->players[4]->position.x - self->position.x;
        distanceFromMidfielder.y = scene->second_team->players[4]->position.y - self->position.y;
        float length = lengthVec2(&distanceFromMidfielder);

        scene->ball->velocity.x = maxShotSpeed  * distanceFromMidfielder.x / length;
        scene->ball->velocity.y = maxShotSpeed  * distanceFromMidfielder.y / length;
    }
    else {
        Vec2 targetPose;

        float lowerPostY = CENTER_Y - goalHeight / 2 + 20.0f;
        float upperPostY = CENTER_Y + goalHeight / 2 - 20.0f;
        float goalX = PITCH_X;
        float length;

        int isClear;
        int cutCounts = 20;
        float cutSize = goalHeight / cutCounts;

        while (--cutCounts) {
            targetPose.x = goalX;
            targetPose.y = lowerPostY + cutSize * (float)(20 - cutCounts);

            distanceFromGoal.x = targetPose.x - self->position.x;
            distanceFromGoal.y = targetPose.y - self->position.y;
            length = lengthVec2(&distanceFromGoal);

            isClear = 1;
            for (int i = 0; i < 6; i++) {
                if (distanceFormShootingLineLocation(self, &targetPose, scene->first_team->players[i]) <= PLAYER_RADIUS
                    && isOpponentOnTheLocationWay(self, &targetPose, scene->first_team->players[i])) {
                    isClear = 0;
                    break;
                }
            }

            if (isClear) {
                scene->ball->velocity.x = maxShotSpeed * distanceFromGoal.x / length;
                scene->ball->velocity.y = maxShotSpeed * distanceFromGoal.y / length;
                break;
            }
        }

        if (!isClear) {
            distanceFromGoal.x = PITCH_X - self->position.x;
            distanceFromGoal.y = CENTER_Y - self->position.y;
            length = lengthVec2(&distanceFromGoal);

            scene->ball->velocity.x = maxShotSpeed * distanceFromGoal.x / length;
            scene->ball->velocity.y = maxShotSpeed * distanceFromGoal.y / length;
        }
    }
}
void shooting_logic_2_1(struct Player *self, struct Scene *scene) {
    float maxShootSpeed = MAX_BALL_VELOCITY * self->talents.shooting / 10;
    Vec2 targetPlayerVector;
    float distance = 0.0f;

    int isClear = 0;
    for (int i = 2; i < 5; i++) {
        isClear = 1;

        for (int j = 0; j < 6; j++) {
            if (distanceFormShootingLine(self, scene->second_team->players[i], scene->first_team->players[j]) <= PLAYER_RADIUS
                && isOpponentOnTheWay(self, scene->second_team->players[i], scene->first_team->players[j])) {
                isClear = 0;
                break;
                }
        }

        if (isClear) {
            targetPlayerVector.x = scene->second_team->players[i]->position.x - self->position.x;
            targetPlayerVector.y = scene->second_team->players[i]->position.y - self->position.y;
            distance = lengthVec2(&targetPlayerVector);
            break;
        }
    }

    if (!isClear) {
        targetPlayerVector.x = scene->second_team->players[5]->position.x - self->position.x;
        targetPlayerVector.y = scene->second_team->players[5]->position.y - self->position.y;
        distance = lengthVec2(&targetPlayerVector);
    }

    if (distance > 0.0f) {
        scene->ball->velocity.x = maxShootSpeed * targetPlayerVector.x / distance;
        scene->ball->velocity.y = maxShootSpeed * targetPlayerVector.y / distance;
    }
    else {
        scene->ball->velocity.x = 0.0f;
        scene->ball->velocity.y = 0.0f;
    }
}
void shooting_logic_2_2(struct Player *self, struct Scene *scene) {
    int isClear = 1;
    int clearTeammate = 5;
    int isThePlayerFurther;
    float maxSpeed = MAX_BALL_VELOCITY * self->talents.shooting / 10;
    float maxShootSpeed = MAX_BALL_VELOCITY * self->talents.shooting / 10;

    Vec2 goalCenter;
    goalCenter.x = PITCH_X;
    goalCenter.y = CENTER_Y;

    bool clearShot = true;
    for (int j = 0; j < PLAYER_COUNT; j++) {
        if (distanceFormShootingLineLocation(self, &goalCenter, scene->first_team->players[j]) < PLAYER_RADIUS * 1.5f
            && isOpponentOnTheLocationWay(self, &goalCenter, scene->first_team->players[j])) {
            clearShot = false;
            break;
        }
    }

    if (clearShot && self->position.x < CENTER_X - PITCH_W / 2) {
        Vec2 goalDistance;
        goalDistance.x = goalCenter.x - self->position.x;
        goalDistance.y = goalCenter.y - self->position.y;
        float length = lengthVec2(&goalDistance);

        scene->ball->velocity.x = maxShootSpeed * goalDistance.x / length;
        scene->ball->velocity.y = maxShootSpeed * goalDistance.y / length;
    }
    else {
        for (int i = 0; i < 5; i++) {
            if (i == 2)
                continue;
            isClear = 1;
            for (int j = 0; j < 6; j++) {
                if (distanceFormShootingLine(self, scene->second_team->players[i], scene->first_team->players[j]) <= PLAYER_RADIUS
                    && isOpponentOnTheWay(self, scene->second_team->players[i], scene->first_team->players[j])) {
                    isClear = 0;
                    break;
                    }
            }

            isThePlayerFurther = scene->second_team->players[i]->position.x < self->position.x;

            if (isClear && isThePlayerFurther) {
                clearTeammate = i;
                break;
            }
        }

        struct Vec2 targetDistance;
        float distance;


        targetDistance.x = scene->second_team->players[clearTeammate]->position.x - self->position.x;
        targetDistance.y = scene->second_team->players[clearTeammate]->position.y - self->position.y;
        distance = lengthVec2(&targetDistance);

        if (distance > 0.0f) {
            scene->ball->velocity.x = maxSpeed * targetDistance.x / distance;
            scene->ball->velocity.y = maxSpeed * targetDistance.y / distance;
        }
        else {
            scene->ball->velocity.x = 0.0f;
            scene->ball->velocity.y = 0.0f;
        }
    }
}
void shooting_logic_2_3(struct Player *self, struct Scene *scene) {
    int isClear = 1;
    int clearTeammate = 5;
    int isThePlayerFurther;
    float maxSpeed = MAX_BALL_VELOCITY * self->talents.shooting / 10;
    float maxShootSpeed = MAX_BALL_VELOCITY * self->talents.shooting / 10;

    Vec2 goalCenter;
    goalCenter.x = PITCH_X;
    goalCenter.y = CENTER_Y;

    bool clearShot = true;
    for (int j = 0; j < PLAYER_COUNT; j++) {
        if (distanceFormShootingLineLocation(self, &goalCenter, scene->first_team->players[j]) < PLAYER_RADIUS * 1.5f
            && isOpponentOnTheLocationWay(self, &goalCenter, scene->first_team->players[j])) {
            clearShot = false;
            break;
        }
    }

    if (clearShot && self->position.x < CENTER_X - PITCH_W / 2) {
        Vec2 goalDistance;
        goalDistance.x = goalCenter.x - self->position.x;
        goalDistance.y = goalCenter.y - self->position.y;
        float length = lengthVec2(&goalDistance);

        scene->ball->velocity.x = maxShootSpeed * goalDistance.x / length;
        scene->ball->velocity.y = maxShootSpeed * goalDistance.y / length;
    }
    else {
        for (int i = 0; i < 5; i++) {
            if (i == 3)
                continue;
            isClear = 1;
            for (int j = 0; j < 6; j++) {
                if (distanceFormShootingLine(self, scene->second_team->players[i], scene->first_team->players[j]) <= PLAYER_RADIUS
                    && isOpponentOnTheWay(self, scene->second_team->players[i], scene->first_team->players[j])) {
                    isClear = 0;
                    break;
                    }
            }

            isThePlayerFurther = scene->second_team->players[i]->position.x < self->position.x;

            if (isClear && isThePlayerFurther) {
                clearTeammate = i;
                break;
            }
        }

        struct Vec2 targetDistance;
        float distance;


        targetDistance.x = scene->second_team->players[clearTeammate]->position.x - self->position.x;
        targetDistance.y = scene->second_team->players[clearTeammate]->position.y - self->position.y;
        distance = lengthVec2(&targetDistance);

        if (distance > 0.0f) {
            scene->ball->velocity.x = maxSpeed * targetDistance.x / distance;
            scene->ball->velocity.y = maxSpeed * targetDistance.y / distance;
        }
        else {
            scene->ball->velocity.x = 0.0f;
            scene->ball->velocity.y = 0.0f;
        }
    }
}
void shooting_logic_2_4(struct Player *self, struct Scene *scene) {
    int isClear = 1;
    int clearTeammate = 5;
    int isThePlayerFurther;
    float maxSpeed = MAX_BALL_VELOCITY * self->talents.shooting / 10;
    float maxShootSpeed = MAX_BALL_VELOCITY * self->talents.shooting / 10;

    Vec2 goalCenter;
    goalCenter.x = PITCH_X;
    goalCenter.y = CENTER_Y;

    bool clearShot = true;
    for (int j = 0; j < PLAYER_COUNT; j++) {
        if (distanceFormShootingLineLocation(self, &goalCenter, scene->first_team->players[j]) < PLAYER_RADIUS * 1.5f
            && isOpponentOnTheLocationWay(self, &goalCenter, scene->first_team->players[j])) {
            clearShot = false;
            break;
        }
    }

    if (clearShot && self->position.x < CENTER_X - PITCH_W / 2) {
        Vec2 goalDistance;
        goalDistance.x = goalCenter.x - self->position.x;
        goalDistance.y = goalCenter.y - self->position.y;
        float length = lengthVec2(&goalDistance);

        scene->ball->velocity.x = maxShootSpeed * goalDistance.x / length;
        scene->ball->velocity.y = maxShootSpeed * goalDistance.y / length;
    }
    else {
        for (int i = 0; i < 5; i++) {
            if (i == 4)
                continue;
            isClear = 1;
            for (int j = 0; j < 6; j++) {
                if (distanceFormShootingLine(self, scene->second_team->players[i], scene->first_team->players[j]) <= PLAYER_RADIUS
                    && isOpponentOnTheWay(self, scene->second_team->players[i], scene->first_team->players[j])) {
                    isClear = 0;
                    break;
                    }
            }

            isThePlayerFurther = scene->second_team->players[i]->position.x < self->position.x;

            if (isClear && isThePlayerFurther) {
                clearTeammate = i;
                break;
            }
        }

        struct Vec2 targetDistance;
        float distance;


        targetDistance.x = scene->second_team->players[clearTeammate]->position.x - self->position.x;
        targetDistance.y = scene->second_team->players[clearTeammate]->position.y - self->position.y;
        distance = lengthVec2(&targetDistance);

        if (distance > 0.0f) {
            scene->ball->velocity.x = maxSpeed * targetDistance.x / distance;
            scene->ball->velocity.y = maxSpeed * targetDistance.y / distance;
        }
        else {
            scene->ball->velocity.x = 0.0f;
            scene->ball->velocity.y = 0.0f;
        }
    }
}
void shooting_logic_2_5(struct Player *self, struct Scene *scene) {
    float maxSpeed = MAX_BALL_VELOCITY * self->talents.shooting / 10;

    int isClear;
    Vec2 targetDistance;

    for (int i = 0; i < 5; i++) {
        if (i == 1 || i == 3)
            continue;
        isClear = 1;
        for (int j = 0; j < 6; j++) {
            if (distanceFormShootingLine(self, scene->second_team->players[i], scene->first_team->players[j]) <= PLAYER_RADIUS
                && isOpponentOnTheWay(self, scene->second_team->players[i], scene->first_team->players[j])) {
                isClear = 0;
                break;
                }
        }

        if (isClear) {
            targetDistance.x = scene->second_team->players[i]->position.x - self->position.x;
            targetDistance.y = scene->second_team->players[i]->position.y - self->position.y;
            float length = lengthVec2(&targetDistance);

            scene->ball->velocity.x = maxSpeed * targetDistance.x / length;
            scene->ball->velocity.y = maxSpeed * targetDistance.y / length;
            break;
        }
    }

    if (!isClear) {
        targetDistance.x = CENTER_X - self->position.x;
        targetDistance.y = PITCH_Y + PITCH_H - self->position.y;
        float length = lengthVec2(&targetDistance);

        scene->ball->velocity.x = maxSpeed * targetDistance.x / length;
        scene->ball->velocity.y = maxSpeed * targetDistance.y / length;
    }
}

/* Team 1 change_state logic */
void change_state_logic_1_0(struct Player *self, struct Scene *scene) {
    struct Vec2 ballDistance;
    ballDistance.x = scene->ball->position.x -self->position.x;
    ballDistance.y = scene->ball->position.y -self->position.y;

    int isTheBallGettingFurther = 0;

    if (dotProduct(&ballDistance, &scene->ball->velocity) > 0.0f)
        isTheBallGettingFurther = 1;

    if (scene->ball->possessor == self) {
        int isClear = 1;
        for (int i = 0; i < 6; i++) {
            if (distanceFromOpponentCalculator(self, scene->second_team->players[i]) <= PLAYER_RADIUS * 4) {
                isClear = 0;
                break;
            }
        }

        if (isClear && self->position.x <= CENTER_X + PITCH_W / 2.0f)
            self->state = MOVING;
        else
            self->state = SHOOTING;
    }
    else if (self->velocity.x == 0.0f && self->velocity.y == 0.0f
        && scene->ball->velocity.x == 0.0f && scene->ball->velocity.y == 0.0f)
        self->state = IDLE;
    else if (lengthVec2(&ballDistance) <= BALL_RADIUS + PLAYER_RADIUS && !isTheBallGettingFurther)
        self->state = INTERCEPTING;
    else
        self->state = MOVING;
}
void change_state_logic_1_1(struct Player *self, struct Scene *scene) {
    struct Vec2 ballDistance;
    ballDistance.x = scene->ball->position.x -self->position.x;
    ballDistance.y = scene->ball->position.y -self->position.y;

    int isTheBallGettingFurther = 0;

    if (dotProduct(&ballDistance, &scene->ball->velocity) > 0.0f)
        isTheBallGettingFurther = 1;

    if (scene->ball->possessor == self)
        self->state = SHOOTING;
    else if (self->velocity.x == 0.0f && self->velocity.y == 0.0f
        && scene->ball->velocity.x == 0.0f && scene->ball->velocity.y == 0.0f)
        self->state = IDLE;
    else if (lengthVec2(&ballDistance) <= BALL_RADIUS + PLAYER_RADIUS && !isTheBallGettingFurther)
        self->state = INTERCEPTING;
    else
        self->state = MOVING;
}
void change_state_logic_1_2(struct Player *self, struct Scene *scene) {
    struct Vec2 ballDistance;
    ballDistance.x = scene->ball->position.x -self->position.x;
    ballDistance.y = scene->ball->position.y -self->position.y;

    int isTheBallGettingFurther = 0;

    if (dotProduct(&ballDistance, &scene->ball->velocity) > 0.0f)
        isTheBallGettingFurther = 1;

    if (scene->ball->possessor == self) {
        int isClear = 1;
        for (int i = 0; i < 6; i++) {
            if (distanceFromOpponentCalculator(self, scene->second_team->players[i]) <= PLAYER_RADIUS * 3) {
                isClear = 0;
                break;
            }
        }

        if (isClear && self->position.x <= CENTER_X + PITCH_W / 3.0f)
            self->state = MOVING;
        else
            self->state = SHOOTING;
    }
    else if (self->velocity.x == 0.0f && self->velocity.y == 0.0f
        && scene->ball->velocity.x == 0.0f && scene->ball->velocity.y == 0.0f)
        self->state = IDLE;
    else if (lengthVec2(&ballDistance) <= BALL_RADIUS + PLAYER_RADIUS && !isTheBallGettingFurther)
        self->state = INTERCEPTING;
    else
        self->state = MOVING;
}
void change_state_logic_1_3(struct Player *self, struct Scene *scene) {
    struct Vec2 ballDistance;
    ballDistance.x = scene->ball->position.x -self->position.x;
    ballDistance.y = scene->ball->position.y -self->position.y;

    int isTheBallGettingFurther = 0;

    if (dotProduct(&ballDistance, &scene->ball->velocity) > 0.0f)
        isTheBallGettingFurther = 1;

    if (scene->ball->possessor == self) {
        int isClear = 1;
        for (int i = 0; i < 6; i++) {
            if (distanceFromOpponentCalculator(self, scene->second_team->players[i]) <= PLAYER_RADIUS * 3) {
                isClear = 0;
                break;
            }
        }

        if (isClear && self->position.x <= CENTER_X + PITCH_W / 3.0f)
            self->state = MOVING;
        else
            self->state = SHOOTING;
    }
    else if (self->velocity.x == 0.0f && self->velocity.y == 0.0f
        && scene->ball->velocity.x == 0.0f && scene->ball->velocity.y == 0.0f)
        self->state = IDLE;
    else if (lengthVec2(&ballDistance) <= BALL_RADIUS + PLAYER_RADIUS && !isTheBallGettingFurther)
        self->state = INTERCEPTING;
    else
        self->state = MOVING;
}
void change_state_logic_1_4(struct Player *self, struct Scene *scene) {
    struct Vec2 ballDistance;
    ballDistance.x = scene->ball->position.x -self->position.x;
    ballDistance.y = scene->ball->position.y -self->position.y;

    int isTheBallGettingFurther = 0;

    if (dotProduct(&ballDistance, &scene->ball->velocity) > 0.0f)
        isTheBallGettingFurther = 1;

    if (scene->ball->possessor == self) {
        int isClear = 1;
        for (int i = 0; i < 6; i++) {
            if (distanceFromOpponentCalculator(self, scene->second_team->players[i]) <= PLAYER_RADIUS * 3) {
                isClear = 0;
                break;
            }
        }

        if (isClear && self->position.x <= CENTER_X + PITCH_W / 2.5f)
            self->state = MOVING;
        else
            self->state = SHOOTING;
    }
    else if (self->velocity.x == 0.0f && self->velocity.y == 0.0f
        && scene->ball->velocity.x == 0.0f && scene->ball->velocity.y == 0.0f)
        self->state = IDLE;
    else if (lengthVec2(&ballDistance) <= BALL_RADIUS + PLAYER_RADIUS && !isTheBallGettingFurther)
        self->state = INTERCEPTING;
    else
        self->state = MOVING;
}
void change_state_logic_1_5(struct Player *self, struct Scene *scene) {
    struct Vec2 ballDistance;
    ballDistance.x = scene->ball->position.x -self->position.x;
    ballDistance.y = scene->ball->position.y -self->position.y;

    int isTheBallGettingFurther = 0;

    if (dotProduct(&ballDistance, &scene->ball->velocity) > 0.0f)
        isTheBallGettingFurther = 1;

    if (scene->ball->possessor == self)
        self->state = SHOOTING;
    else if (self->velocity.x == 0.0f && self->velocity.y == 0.0f
        && scene->ball->velocity.x == 0.0f && scene->ball->velocity.y == 0.0f)
        self->state = IDLE;
    else if (lengthVec2(&ballDistance) <= BALL_RADIUS + PLAYER_RADIUS && !isTheBallGettingFurther)
        self->state = INTERCEPTING;
    else
        self->state = MOVING;
}
/* Team 2 change_state logic */
void change_state_logic_2_0(struct Player *self, struct Scene *scene) {
    struct Vec2 ballDistance;
    ballDistance.x = scene->ball->position.x -self->position.x;
    ballDistance.y = scene->ball->position.y -self->position.y;

    int isTheBallGettingFurther = 0;

    if (dotProduct(&ballDistance, &scene->ball->velocity) > 0.0f)
        isTheBallGettingFurther = 1;

    if (scene->ball->possessor == self) {
        int isClear = 1;
        for (int i = 0; i < 6; i++) {
            if (distanceFromOpponentCalculator(self, scene->first_team->players[i]) <= PLAYER_RADIUS * 4) {
                isClear = 0;
                break;
            }
        }

        if (isClear && self->position.x >= CENTER_X - PITCH_W / 2.0f)
            self->state = MOVING;
        else
            self->state = SHOOTING;
    }
    else if (self->velocity.x == 0.0f && self->velocity.y == 0.0f
        && scene->ball->velocity.x == 0.0f && scene->ball->velocity.y == 0.0f)
        self->state = IDLE;
    else if (lengthVec2(&ballDistance) <= BALL_RADIUS + PLAYER_RADIUS && !isTheBallGettingFurther)
        self->state = INTERCEPTING;
    else
        self->state = MOVING;
}
void change_state_logic_2_1(struct Player *self, struct Scene *scene) {
    struct Vec2 ballDistance;
    ballDistance.x = scene->ball->position.x -self->position.x;
    ballDistance.y = scene->ball->position.y -self->position.y;

    int isTheBallGettingFurther = 0;

    if (dotProduct(&ballDistance, &scene->ball->velocity) > 0.0f)
        isTheBallGettingFurther = 1;

    if (scene->ball->possessor == self)
        self->state = SHOOTING;
    else if (self->velocity.x == 0.0f && self->velocity.y == 0.0f
        && scene->ball->velocity.x == 0.0f && scene->ball->velocity.y == 0.0f)
        self->state = IDLE;
    else if (lengthVec2(&ballDistance) <= BALL_RADIUS + PLAYER_RADIUS && !isTheBallGettingFurther)
        self->state = INTERCEPTING;
    else
        self->state = MOVING;
}
void change_state_logic_2_2(struct Player *self, struct Scene *scene) {
    struct Vec2 ballDistance;
    ballDistance.x = scene->ball->position.x -self->position.x;
    ballDistance.y = scene->ball->position.y -self->position.y;

    int isTheBallGettingFurther = 0;

    if (dotProduct(&ballDistance, &scene->ball->velocity) > 0.0f)
        isTheBallGettingFurther = 1;

    if (scene->ball->possessor == self) {
        int isClear = 1;
        for (int i = 0; i < 6; i++) {
            if (distanceFromOpponentCalculator(self, scene->first_team->players[i]) <= PLAYER_RADIUS * 3) {
                isClear = 0;
                break;
            }
        }

        if (isClear && self->position.x >= CENTER_X - PITCH_W / 3.0f)
            self->state = MOVING;
        else
            self->state = SHOOTING;
    }
    else if (self->velocity.x == 0.0f && self->velocity.y == 0.0f
        && scene->ball->velocity.x == 0.0f && scene->ball->velocity.y == 0.0f)
        self->state = IDLE;
    else if (lengthVec2(&ballDistance) <= BALL_RADIUS + PLAYER_RADIUS && !isTheBallGettingFurther)
        self->state = INTERCEPTING;
    else
        self->state = MOVING;
}
void change_state_logic_2_3(struct Player *self, struct Scene *scene) {
    struct Vec2 ballDistance;
    ballDistance.x = scene->ball->position.x -self->position.x;
    ballDistance.y = scene->ball->position.y -self->position.y;

    int isTheBallGettingFurther = 0;

    if (dotProduct(&ballDistance, &scene->ball->velocity) > 0.0f)
        isTheBallGettingFurther = 1;

    if (scene->ball->possessor == self) {
        int isClear = 1;
        for (int i = 0; i < 6; i++) {
            if (distanceFromOpponentCalculator(self, scene->first_team->players[i]) <= PLAYER_RADIUS * 3) {
                isClear = 0;
                break;
            }
        }

        if (isClear && self->position.x >= CENTER_X - PITCH_W / 3.0f)
            self->state = MOVING;
        else
            self->state = SHOOTING;
    }
    else if (self->velocity.x == 0.0f && self->velocity.y == 0.0f
        && scene->ball->velocity.x == 0.0f && scene->ball->velocity.y == 0.0f)
        self->state = IDLE;
    else if (lengthVec2(&ballDistance) <= BALL_RADIUS + PLAYER_RADIUS && !isTheBallGettingFurther)
        self->state = INTERCEPTING;
    else
        self->state = MOVING;
}
void change_state_logic_2_4(struct Player *self, struct Scene *scene) {
    struct Vec2 ballDistance;
    ballDistance.x = scene->ball->position.x -self->position.x;
    ballDistance.y = scene->ball->position.y -self->position.y;

    int isTheBallGettingFurther = 0;

    if (dotProduct(&ballDistance, &scene->ball->velocity) > 0.0f)
        isTheBallGettingFurther = 1;

    if (scene->ball->possessor == self) {
        int isClear = 1;
        for (int i = 0; i < 6; i++) {
            if (distanceFromOpponentCalculator(self, scene->first_team->players[i]) <= PLAYER_RADIUS * 3) {
                isClear = 0;
                break;
            }
        }

        if (isClear && self->position.x >= CENTER_X - PITCH_W / 2.5f)
            self->state = MOVING;
        else
            self->state = SHOOTING;
    }
    else if (self->velocity.x == 0.0f && self->velocity.y == 0.0f
        && scene->ball->velocity.x == 0.0f && scene->ball->velocity.y == 0.0f)
        self->state = IDLE;
    else if (lengthVec2(&ballDistance) <= BALL_RADIUS + PLAYER_RADIUS && !isTheBallGettingFurther)
        self->state = INTERCEPTING;
    else
        self->state = MOVING;
}
void change_state_logic_2_5(struct Player *self, struct Scene *scene) {
    struct Vec2 ballDistance;
    ballDistance.x = scene->ball->position.x -self->position.x;
    ballDistance.y = scene->ball->position.y -self->position.y;

    int isTheBallGettingFurther = 0;

    if (dotProduct(&ballDistance, &scene->ball->velocity) > 0.0f)
        isTheBallGettingFurther = 1;

    if (scene->ball->possessor == self)
        self->state = SHOOTING;
    else if (self->velocity.x == 0.0f && self->velocity.y == 0.0f
        && scene->ball->velocity.x == 0.0f && scene->ball->velocity.y == 0.0f)
        self->state = IDLE;
    else if (lengthVec2(&ballDistance) <= BALL_RADIUS + PLAYER_RADIUS && !isTheBallGettingFurther)
        self->state = INTERCEPTING;
    else
        self->state = MOVING;
}

/* -------------------------------------------------------------------------
 * Lookup tables for factory
 * ------------------------------------------------------------------------- */
static PlayerLogicFn team1_movement[6] = {
    movement_logic_1_0, movement_logic_1_1, movement_logic_1_2,
    movement_logic_1_3, movement_logic_1_4, movement_logic_1_5
};

static PlayerLogicFn team2_movement[6] = {
    movement_logic_2_0, movement_logic_2_1, movement_logic_2_2,
    movement_logic_2_3, movement_logic_2_4, movement_logic_2_5
};

static PlayerLogicFn team1_shooting[6] = {
    shooting_logic_1_0, shooting_logic_1_1, shooting_logic_1_2,
    shooting_logic_1_3, shooting_logic_1_4, shooting_logic_1_5
};

static PlayerLogicFn team2_shooting[6] = {
    shooting_logic_2_0, shooting_logic_2_1, shooting_logic_2_2,
    shooting_logic_2_3, shooting_logic_2_4, shooting_logic_2_5
};

static PlayerLogicFn team1_change_state[6] = {
    change_state_logic_1_0, change_state_logic_1_1, change_state_logic_1_2,
    change_state_logic_1_3, change_state_logic_1_4, change_state_logic_1_5
};

static PlayerLogicFn team2_change_state[6] = {
    change_state_logic_2_0, change_state_logic_2_1, change_state_logic_2_2,
    change_state_logic_2_3, change_state_logic_2_4, change_state_logic_2_5
};

/* -------------------------------------------------------------------------
 * Factory functions
 * ------------------------------------------------------------------------- */
PlayerLogicFn get_movement_logic(int team, int kit) {
    if (coach_both_teams) return team1_movement[kit];
    return (team == 1) ? team1_movement[kit] : team2_movement[kit];
}

PlayerLogicFn get_shooting_logic(int team, int kit) {
    if (coach_both_teams) return team1_shooting[kit];
    return (team == 1) ? team1_shooting[kit] : team2_shooting[kit];
}

PlayerLogicFn get_change_state_logic(int team, int kit) {
    if (coach_both_teams) return team1_change_state[kit];
    return (team == 1) ? team1_change_state[kit] : team2_change_state[kit];
}

/* -------------------------------------------------------------------------
 * TALENTS
 *  TODO 2: Replace these default values with your desired skill points.
 * ------------------------------------------------------------------------- */
/* Team 1 */
static struct Talents team1_talents[6] = {
    {1, 6, 4, 9},
    {10, 3, 1, 6},
    {2, 6, 4, 8},
    {7, 4, 3, 6},
    {3, 4, 5, 8},
    {6, 3, 2, 9},
};

/* Team 2 */
static struct Talents team2_talents[6] = {
    {1, 5, 4, 6},
    {8, 5, 1, 6},
    {3, 5, 4, 7},
    {4, 6, 3, 7},
    {2, 5, 6, 7},
    {6, 2, 1, 7},
};

struct Talents get_talents(int team, int kit) {
    if (coach_both_teams) return team1_talents[kit];
    return (team == 1) ? team1_talents[kit] : team2_talents[kit];
}


/* -------------------------------------------------------------------------
 * Positioning
 *  TODO 3: Decide players positions at kick-off.
 *        Players must stay on their half, outside the center circle.
 *        Keep in mind that the kick-off team's first player will automatically
 *             be placed at the center of the pitch.
 * ------------------------------------------------------------------------- */
/* Team 1 */
static struct Vec2 team1_positions[6] = {
    {CENTER_X - 150, CENTER_Y},
    {CENTER_X - 350, CENTER_Y},
    {CENTER_X - 250, CENTER_Y - 150.0f},
    {CENTER_X - 200, CENTER_Y + 150.0f},
    {CENTER_X - 250, CENTER_Y},
    {PITCH_X + PLAYER_RADIUS, CENTER_Y},
};

/* Team 2 */
static struct Vec2 team2_positions[6] = {
    {CENTER_X + 150, CENTER_Y},
    {CENTER_X + 320, CENTER_Y},
    {CENTER_X + 250, CENTER_Y - 150.0f},
    {CENTER_X + 200, CENTER_Y + 150.0f},
    {CENTER_X + 250, CENTER_Y},
    {SCREEN_WIDTH - PITCH_X - PLAYER_RADIUS, CENTER_Y},
};

struct Vec2 get_positions(int team, int kit) {
    return (team == 1) ? team1_positions[kit] : team2_positions[kit];
}
