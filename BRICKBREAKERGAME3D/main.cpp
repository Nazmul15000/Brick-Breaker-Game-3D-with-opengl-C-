#include <GL/glut.h>
#include <cmath>
#include <cstdio>
#include <cstring>

const int windowWidth = 800;
const int windowHeight = 600;

float paddleX = 0.0f;
float paddleWidth = 2.5f;

float ballX = 0.0f;
float ballY = -3.5f;
float ballDX = 0.07f;
float ballDY = 0.07f;
float ballRadius = 0.25f;

const int maxRows = 7;
const int maxCols = 11;
bool bricks[maxRows][maxCols];
int rows = 5, cols = 7;

int level = 1;
const int maxLevel = 3;  // 3 levels

bool gameOver = false;
bool gameWon = false;
int score = 0;
int lives = 3;
bool paused = false;
bool inMainMenu = true;

float brickRotationAngle = 0.0f; // rotating bricks for dynamic 3D effect

void clearBricks() {
    for (int i = 0; i < maxRows; ++i)
        for (int j = 0; j < maxCols; ++j)
            bricks[i][j] = false;
}

void setBirdShape() {
    clearBricks();
    rows = 5; cols = 7;
    bricks[2][0] = true;
    bricks[2][6] = true;
    bricks[1][1] = true;
    bricks[1][5] = true;
    bricks[0][2] = true;
    bricks[0][4] = true;
    for (int i = 1; i <= 3; ++i) bricks[i][3] = true;
    bricks[4][2] = true; bricks[4][3] = true; bricks[4][4] = true;
}

void setCarShape() {
    clearBricks();
    rows = 5; cols = 7;
    bricks[4][1] = true; bricks[4][5] = true;
    for (int j = 1; j <= 5; ++j) bricks[3][j] = true;
    for (int j = 2; j <= 4; ++j) bricks[2][j] = true;
    bricks[1][3] = true;
    bricks[2][1] = true; bricks[2][5] = true;
}

void setGunShape() {
    clearBricks();
    rows = 7; cols = 11;

    // Gun barrel (vertical line in middle)
    for (int i = 0; i < 6; ++i) {
        bricks[i][5] = true;
    }
    // Gun handle (horizontal line at bottom)
    bricks[6][3] = true;
    bricks[6][4] = true;
    bricks[6][5] = true;
    bricks[6][6] = true;
    bricks[6][7] = true;

    // Trigger guard (a kind of arch below barrel)
    bricks[4][3] = true;
    bricks[5][3] = true;
    bricks[5][4] = true;

    // Small side "detail"
    bricks[2][4] = true;
    bricks[3][4] = true;
    bricks[3][6] = true;
    bricks[2][6] = true;
}

void initBricks() {
    switch(level) {
        case 1: setBirdShape(); break;
        case 2: setCarShape(); break;
        case 3: setGunShape(); break;
        default: setBirdShape(); break;
    }
}

void setupLighting() {
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_LIGHT1);

    // Main light
    GLfloat ambient0[] = {0.2f, 0.2f, 0.25f, 1.0f};
    GLfloat diffuse0[] = {0.8f, 0.8f, 0.9f, 1.0f};
    GLfloat specular0[] = {1.0f, 1.0f, 1.0f, 1.0f};
    GLfloat pos0[] = {5.0f, 5.0f, 8.0f, 1.0f};

    glLightfv(GL_LIGHT0, GL_AMBIENT, ambient0);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, diffuse0);
    glLightfv(GL_LIGHT0, GL_SPECULAR, specular0);
    glLightfv(GL_LIGHT0, GL_POSITION, pos0);

    // Fill light from opposite side
    GLfloat ambient1[] = {0.1f, 0.1f, 0.1f, 1.0f};
    GLfloat diffuse1[] = {0.3f, 0.3f, 0.35f, 1.0f};
    GLfloat specular1[] = {0.5f, 0.5f, 0.5f, 1.0f};
    GLfloat pos1[] = {-5.0f, 3.0f, 5.0f, 1.0f};

    glLightfv(GL_LIGHT1, GL_AMBIENT, ambient1);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, diffuse1);
    glLightfv(GL_LIGHT1, GL_SPECULAR, specular1);
    glLightfv(GL_LIGHT1, GL_POSITION, pos1);

    // Enable color tracking
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT, GL_AMBIENT_AND_DIFFUSE);

    // Material properties
    GLfloat mat_specular[] = {0.7f, 0.7f, 0.7f, 1.0f};
    GLfloat mat_shininess[] = {50.0f};
    glMaterialfv(GL_FRONT, GL_SPECULAR, mat_specular);
    glMaterialfv(GL_FRONT, GL_SHININESS, mat_shininess);
}

void drawFloor() {
    glDisable(GL_LIGHTING);
    glColor3f(0.12f, 0.12f, 0.18f);
    glBegin(GL_QUADS);
    glVertex3f(-10, -5, -10);
    glVertex3f(10, -5, -10);
    glVertex3f(10, -5, 10);
    glVertex3f(-10, -5, 10);
    glEnd();

    // Draw subtle grid lines on floor
    glColor3f(0.2f, 0.2f, 0.3f);
    glBegin(GL_LINES);
    for (int i = -10; i <= 10; ++i) {
        glVertex3f(i, -4.99f, -10);
        glVertex3f(i, -4.99f, 10);
        glVertex3f(-10, -4.99f, i);
        glVertex3f(10, -4.99f, i);
    }
    glEnd();
    glEnable(GL_LIGHTING);
}

void drawCube(float x, float y, float w, float h, float d, float r, float g, float b, float rotation=0.0f) {
    glPushMatrix();
    glTranslatef(x, y, 0);
    glRotatef(rotation, 0, 1, 0);
    glScalef(w, h, d);
    glColor3f(r, g, b);
    glutSolidCube(1.0f);
    glPopMatrix();
}

void drawPaddle() {
    // Paddle is shiny blue
    drawCube(paddleX, -4.0f, paddleWidth, 0.5f, 1.0f, 0.1f, 0.3f, 0.8f, 15.0f);
}

void drawBall() {
    glPushMatrix();
    glTranslatef(ballX, ballY, 0);
    GLfloat mat_emission[] = {0.3f, 0.1f, 0.0f, 1.0f};
    glMaterialfv(GL_FRONT, GL_EMISSION, mat_emission);
    glColor3f(1.0f, 0.4f, 0.0f);
    glutSolidSphere(ballRadius, 32, 32);
    GLfloat mat_emissionOff[] = {0.0f, 0.0f, 0.0f, 1.0f};
    glMaterialfv(GL_FRONT, GL_EMISSION, mat_emissionOff);
    glPopMatrix();
}

void drawBricks() {
    float startX = -((float)cols - 1) * 1.0f;
    float startY = 3.0f;
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < cols; ++j) {
            if (bricks[i][j]) {
                float x = startX + j * 2.0f;
                float y = startY - i * 1.0f;
                // Color varies subtly for 3D effect
                float red = 0.7f + 0.3f * sin((float)j * 0.5f + brickRotationAngle * 0.1f);
                float green = 0.2f + 0.3f * cos((float)i * 0.3f + brickRotationAngle * 0.15f);
                float blue = 0.2f;
                drawCube(x, y, 1.8f, 0.7f, 0.8f, red, green, blue, brickRotationAngle);
            }
        }
    }
}

void drawText(float x, float y, const char* msg, void* font = GLUT_BITMAP_HELVETICA_18) {
    glDisable(GL_LIGHTING);
    glColor3f(1, 1, 1);
    glRasterPos2f(x, y);
    for (int i = 0; msg[i] != '\0'; ++i)
        glutBitmapCharacter(font, msg[i]);
    glEnable(GL_LIGHTING);
}

void renderGameOverMessage() {
    drawText(-0.15f, 0.0f, "GAME OVER", GLUT_BITMAP_HELVETICA_18);
    drawText(-0.5f, -0.15f, "Press R to Restart", GLUT_BITMAP_HELVETICA_12);
}

void renderWinMessage() {
    drawText(-0.1f, 0.0f, "YOU WIN!", GLUT_BITMAP_HELVETICA_18);
    drawText(-0.5f, -0.15f, "Press R to Restart", GLUT_BITMAP_HELVETICA_12);
}

void renderScore() {
    char s[64];
    sprintf(s, "Score: %d | Lives: %d | Level: %d", score, lives, level);
    drawText(-0.95f, 0.9f, s, GLUT_BITMAP_HELVETICA_12);
}

void renderMainMenu() {
    drawText(-0.4f, 0.1f, "3D Brick Breaker", GLUT_BITMAP_HELVETICA_18);
    drawText(-0.6f, -0.1f, "Press ENTER to Start", GLUT_BITMAP_HELVETICA_18);
    drawText(-0.5f, -0.3f, "Press ESC to Quit", GLUT_BITMAP_HELVETICA_12);
}

void resetBall() {
    ballX = 0.0f;
    ballY = -3.5f;
    ballDX = 0.07f * ((rand() % 2) ? 1 : -1);
    ballDY = 0.07f;
}

void update(int val) {
    if (paused || inMainMenu || gameOver || gameWon) {
        glutPostRedisplay();
        return;
    }

    ballX += ballDX;
    ballY += ballDY;

    // Bounce off walls
    if (ballX - ballRadius < -8) {
        ballX = -8 + ballRadius;
        ballDX = -ballDX;
    }
    if (ballX + ballRadius > 8) {
        ballX = 8 - ballRadius;
        ballDX = -ballDX;
    }
    if (ballY + ballRadius > 5) {
        ballY = 5 - ballRadius;
        ballDY = -ballDY;
    }

    // Paddle collision
    if (ballY - ballRadius < -4.25f && ballY - ballRadius > -4.75f) {
        if (ballX > paddleX - paddleWidth/2 && ballX < paddleX + paddleWidth/2) {
            ballDY = fabs(ballDY);
            // Slight change in horizontal speed based on where ball hits paddle
            float hitPos = (ballX - paddleX) / (paddleWidth / 2);
            ballDX = hitPos * 0.1f;
        }
    }

    // Brick collision
    float startX = -((float)cols - 1) * 1.0f;
    float startY = 3.0f;
    bool hitBrick = false;
    for (int i = 0; i < rows && !hitBrick; ++i) {
        for (int j = 0; j < cols && !hitBrick; ++j) {
            if (bricks[i][j]) {
                float bx = startX + j * 2.0f;
                float by = startY - i * 1.0f;
                // Check collision roughly as ball hitting cube bounds
                if (ballX + ballRadius > bx - 0.9f && ballX - ballRadius < bx + 0.9f &&
                    ballY + ballRadius > by - 0.35f && ballY - ballRadius < by + 0.35f) {
                    bricks[i][j] = false;
                    score += 10;
                    ballDY = -ballDY;
                    hitBrick = true;
                }
            }
        }
    }

    // Check lose
    if (ballY - ballRadius < -5) {
        lives--;
        if (lives <= 0) {
            gameOver = true;
        } else {
            resetBall();
        }
    }

    // Check win (all bricks destroyed)
    bool allDestroyed = true;
    for (int i = 0; i < rows && allDestroyed; ++i) {
        for (int j = 0; j < cols && allDestroyed; ++j) {
            if (bricks[i][j]) allDestroyed = false;
        }
    }
    if (allDestroyed) {
        level++;
        if (level > maxLevel) {
            gameWon = true;
        } else {
            initBricks();
            resetBall();
        }
    }

    brickRotationAngle += 0.8f; // rotate bricks slightly each frame

    glutPostRedisplay();
    glutTimerFunc(16, update, 0);
}

void renderScene() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glLoadIdentity();

    // Camera
    gluLookAt(0, 0, 18,
              0, 0, 0,
              0, 1, 0);

    drawFloor();
    drawBricks();
    drawPaddle();
    drawBall();

    // 2D UI Overlay
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(-1, 1, -1, 1);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    if (inMainMenu) {
        renderMainMenu();
    } else if (gameOver) {
        renderGameOverMessage();
    } else if (gameWon) {
        renderWinMessage();
    } else {
        renderScore();
    }

    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);

    glutSwapBuffers();
}

void handleKeyboard(unsigned char key, int x, int y) {
    if (inMainMenu) {
        if (key == 13) { // ENTER
            inMainMenu = false;
            paused = false;
            initBricks();
            glutTimerFunc(16, update, 0);
        } else if (key == 27) { // ESC
            exit(0);
        }
        return;
    }
    if (gameOver || gameWon) {
        if (key == 'r' || key == 'R') {
            gameOver = false;
            gameWon = false;
            lives = 3;
            score = 0;
            level = 1;
            initBricks();
            resetBall();
            paused = false;
            glutTimerFunc(16, update, 0);
        }
        return;
    }
    if (key == 27) {
        exit(0);
    }
}

void handleSpecialKeys(int key, int x, int y) {
    if (key == GLUT_KEY_LEFT) {
        paddleX -= 0.5f;
        if (paddleX - paddleWidth / 2 < -8) paddleX = -8 + paddleWidth / 2;
    } else if (key == GLUT_KEY_RIGHT) {
        paddleX += 0.5f;
        if (paddleX + paddleWidth / 2 > 8) paddleX = 8 - paddleWidth / 2;
    }
    glutPostRedisplay();
}

void handleMouse(int x, int y) {
    if (inMainMenu || gameOver || gameWon) return;
    float fx = ((float)x / windowWidth) * 16.0f - 8.0f;
    paddleX = fx;
    if (paddleX - paddleWidth / 2 < -8) paddleX = -8 + paddleWidth / 2;
    if (paddleX + paddleWidth / 2 > 8) paddleX = 8 - paddleWidth / 2;
    glutPostRedisplay();
}

void initialize() {
    glEnable(GL_DEPTH_TEST);
    glShadeModel(GL_SMOOTH);
    glClearColor(0.05f, 0.05f, 0.1f, 1.0f);

    setupLighting();

    inMainMenu = true;
    paused = true;
    gameOver = false;
    gameWon = false;

    paddleX = 0.0f;
    resetBall();
}

void reshape(int w, int h) {
    if (h == 0) h = 1;
    float ratio = (float)w / (float)h;
    glViewport(0, 0, w, h);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45, ratio, 1, 100);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(windowWidth, windowHeight);
    glutCreateWindow("3D Brick Breaker - Enhanced Visuals");

    initialize();

    glutDisplayFunc(renderScene);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(handleKeyboard);
    glutSpecialFunc(handleSpecialKeys);
    glutPassiveMotionFunc(handleMouse);

    glutTimerFunc(16, update, 0);

    glutMainLoop();
    return 0;
}
