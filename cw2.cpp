#define FREEGLUT_STATIC
#define GLUT_DISABLE_ATEXIT_HACK
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <GL/freeglut.h>
#include <vector>
using namespace std;

//set pi value
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// Rotation angles
int window_width = 800;
int window_height = 600;

// Ðý×ª½Ç¶È
float angle_x = 0.0f;  // Rotation angle around the X-axis
float angle_y = 0.0f;  // Rotation angle around the Y-axis

float carTheta = 0.0f; // Rotation angle of the car on the circular path (in degrees)

bool isPaused = false;
float speedFactor = 1.0f;

// Mouse drag related variables
int last_mouse_x = 0;
int last_mouse_y = 0;
bool is_mouse_dragging = false;

float leftDoorAngle = 0.0f;  // Left door rotation angle
float rightDoorAngle = 0.0f; // Right door rotation angle

struct image {
    GLint imageWidth;
    GLint imageHeight;
    GLint pixelLength;
};

image imageTexture[20];
vector<GLubyte*>p;
GLuint textures[25];

void ReadImage(const char path[256], GLint& imagewidth, GLint& imageheight, GLint& pixellength) {
    GLubyte* pixeldata;
    FILE* pfile;
    fopen_s(&pfile, path, "rb");
    if (pfile == 0) exit(0);
    
    fseek(pfile, 0x0012, SEEK_SET);
    fread(&imagewidth, sizeof(imagewidth), 1, pfile);
    fread(&imageheight, sizeof(imageheight), 1, pfile);

    pixellength = imagewidth * 3;
    while (pixellength % 4 != 0)pixellength++;
    pixellength *= imageheight;

    pixeldata = (GLubyte*)malloc(pixellength);
    if (pixeldata == 0) exit(0);

    fseek(pfile, 54, SEEK_SET);
    fread(pixeldata, pixellength, 1, pfile);
    p.push_back(pixeldata);
    fclose(pfile);
}

void setTexture() {
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glShadeModel(GL_FLAT);
    glEnable(GL_TEXTURE_2D);
    const char* pictures[8] = {
        "texture/floor.bmp",
        "texture/wall.bmp",
        "texture/carpet.bmp",
        "texture/bed.bmp",
        "texture/wood.bmp",
        "texture/wood2.bmp",
        "texture/wood3.bmp",
        "texture/picture.bmp"
    };

    for (int i = 0; i < 8; i++) {
        ReadImage(pictures[i], imageTexture[i].imageWidth, imageTexture[i].imageHeight, imageTexture[i].pixelLength);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        // Create texture for the number i texture
        glGenTextures(1, &textures[i]);
        // Bind the coresponding texture to the unique ID
        glBindTexture(GL_TEXTURE_2D, textures[i]);
        glTexImage2D(GL_TEXTURE_2D, 0, 3, imageTexture[i].imageWidth, imageTexture[i].imageHeight, 0, GL_BGR_EXT, GL_UNSIGNED_BYTE, p[i]);
        
        // Apply GL_MODULATE to combine the texture with material color
        glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);

        if (i == 7) {
            // Use GL_CLAMP and linear filtering for textures[7]
            glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
            glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
            glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        }
        else {
            // Use GL_REPEAT and NEAREST for other textures
            glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
            glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
            glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
            glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        }
    }
}

// Function to draw a textured cube
// Parameters:
// textureID: The bound texture ID
// x, y, z: The center position of the cube
// width, height, depth: The actual dimensions of the cube
void drawTexturedCube(GLuint textureID, float x, float y, float z, float width, float height, float depth) {
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, textureID);
    glPushMatrix();
    glColor3f(1.0f, 1.0f, 1.0f); // Ensure color does not alter the texture
    glTranslatef(x, y, z); // Translate the cube to the specified center position
    
    float hw = width * 0.5f;
    float hh = height * 0.5f;
    float hd = depth * 0.5f;

    glBegin(GL_QUADS);
    // Front face (z = +hd)
    glTexCoord2f(0.0f, 0.0f); glVertex3f(-hw, -hh, hd);
    glTexCoord2f(1.0f, 0.0f); glVertex3f(hw, -hh, hd);
    glTexCoord2f(1.0f, 1.0f); glVertex3f(hw, hh, hd);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(-hw, hh, hd);

    // Back face (z = -hd)
    glTexCoord2f(0.0f, 0.0f); glVertex3f(hw, -hh, -hd);
    glTexCoord2f(1.0f, 0.0f); glVertex3f(-hw, -hh, -hd);
    glTexCoord2f(1.0f, 1.0f); glVertex3f(-hw, hh, -hd);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(hw, hh, -hd);

    // Left face (x = -hw)
    glTexCoord2f(0.0f, 0.0f); glVertex3f(-hw, -hh, -hd);
    glTexCoord2f(1.0f, 0.0f); glVertex3f(-hw, -hh, hd);
    glTexCoord2f(1.0f, 1.0f); glVertex3f(-hw, hh, hd);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(-hw, hh, -hd);

    // Right face (x = +hw)
    glTexCoord2f(0.0f, 0.0f); glVertex3f(hw, -hh, hd);
    glTexCoord2f(1.0f, 0.0f); glVertex3f(hw, -hh, -hd);
    glTexCoord2f(1.0f, 1.0f); glVertex3f(hw, hh, -hd);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(hw, hh, hd);

    // Top face (y = +hh)
    glTexCoord2f(0.0f, 0.0f); glVertex3f(-hw, hh, hd);
    glTexCoord2f(1.0f, 0.0f); glVertex3f(hw, hh, hd);
    glTexCoord2f(1.0f, 1.0f); glVertex3f(hw, hh, -hd);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(-hw, hh, -hd);

    // Bottom face (y = -hh)
    glTexCoord2f(0.0f, 0.0f); glVertex3f(-hw, -hh, -hd);
    glTexCoord2f(1.0f, 0.0f); glVertex3f(hw, -hh, -hd);
    glTexCoord2f(1.0f, 1.0f); glVertex3f(hw, -hh, hd);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(-hw, -hh, hd);
    glEnd();

    glPopMatrix();
    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_TEXTURE_2D);
}


void setupSunlight() {
    // Directional light position
    GLfloat light_position[] = {-10.0f, 5.0f, -2.0f, 1.0f };
    GLfloat light_diffuse[] = { 0.3f, 0.3f, 0.29f, 0.5f };
    GLfloat light_specular[] = { 1.0f, 1.0f, 1.0f, 1.0f };
    GLfloat light_ambient[] = { 0.3f, 0.3f, 0.3f, 1.0f };

    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glDepthFunc(GL_LEQUAL);
    glEnable(GL_DEPTH_TEST);

    // Set light properties
    glLightfv(GL_LIGHT0, GL_POSITION, light_position);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, light_diffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, light_specular);
    glLightfv(GL_LIGHT0, GL_AMBIENT, light_ambient);

    // Enable color tracking material properties
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT, GL_AMBIENT_AND_DIFFUSE);
}

// Draw the floor
void drawFloor() {
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, textures[0]);

    glBegin(GL_QUADS);
    glColor3f(1.0f, 1.0f, 1.0f);
    
    // Draw the floor (y = -1)
    // Four vertices: (-5,-1,-5), (5,-1,-5), (5,-1,-5), (-5,-1,-5)
    glTexCoord2f(0.0f, 0.0f); glVertex3f(-5.0f, -1.0f, -5.0f);
    glTexCoord2f(5.0f, 0.0f); glVertex3f(5.0f, -1.0f, -5.0f);
    glTexCoord2f(5.0f, 5.0f); glVertex3f(5.0f, -1.0f, 5.0f);
    glTexCoord2f(0.0f, 5.0f); glVertex3f(-5.0f, -1.0f, 5.0f);

    glEnd();

    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_TEXTURE_2D);
}

// Draw walls
void drawWall() {
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, textures[1]);
    glColor3f(1.0f, 1.0f, 1.0f);

    // Draw the back wall (z = -5)
    // Four vertices: (-5,-1,-5), (5,-1,-5), (5,4,-5), (-5,4,-5)
    glBegin(GL_QUADS);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(-5.0f, -1.0f, -5.0f);
    glTexCoord2f(5.0f, 0.0f); glVertex3f(5.0f, -1.0f, -5.0f);
    glTexCoord2f(5.0f, 5.0f); glVertex3f(5.0f, 4.0f, -5.0f);
    glTexCoord2f(0.0f, 5.0f); glVertex3f(-5.0f, 4.0f, -5.0f);
    glEnd();

    // Left wall (x = -5)
    // The entire wall spans y [-1,4], z [-5,5], divided into four sections to avoid the window area

    // Top part: y [3.05,4.0], z [-3,-1]
    glBegin(GL_QUADS);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(-5.0f, 3.05f, -3.0f);
    glTexCoord2f(1.0f, 0.0f); glVertex3f(-5.0f, 3.05f, -1.0f);
    glTexCoord2f(1.0f, 1.0f); glVertex3f(-5.0f, 4.00f, -1.0f);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(-5.0f, 4.00f, -3.0f);
    glEnd();

    // Bottom part: y [-1.0,0.95], z [-3,-1]
    glBegin(GL_QUADS);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(-5.0f, -1.0f, -3.0f);
    glTexCoord2f(1.0f, 0.0f); glVertex3f(-5.0f, -1.0f, -1.0f);
    glTexCoord2f(1.0f, 1.0f); glVertex3f(-5.0f, 0.95f, -1.0f);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(-5.0f, 0.95f, -3.0f);
    glEnd();

    // Left part: y [-1,4], z [-5,-3]
    glBegin(GL_QUADS);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(-5.0f, -1.0f, -5.0f);
    glTexCoord2f(1.0f, 0.0f); glVertex3f(-5.0f, -1.0f, -3.0f);
    glTexCoord2f(1.0f, 1.0f); glVertex3f(-5.0f, 4.0f, -3.0f);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(-5.0f, 4.0f, -5.0f);
    glEnd();

    // Right part: y [-1,4], z [-1,5]
    glBegin(GL_QUADS);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(-5.0f, -1.0f, -1.0f);
    glTexCoord2f(2.0f, 0.0f); glVertex3f(-5.0f, -1.0f, 5.0f);
    glTexCoord2f(2.0f, 1.0f); glVertex3f(-5.0f, 4.0f, 5.0f);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(-5.0f, 4.0f, -1.0f);
    glEnd();

    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_TEXTURE_2D);

    // Add window
    glPushMatrix();
    glColor4f(0.7f, 0.9f, 1.0f, 0.8f);
    glTranslatef(-5.0f, 2.0f, -2.0f);
    glScalef(0.11f, 2.1f, 2.0f);  // Window dimensions: width 0.11, height 2.1, depth 2.0
    glutSolidCube(1.0f);
    glPopMatrix();

    // Window frame (surrounding borders)
    glColor3f(0.5f, 0.3f, 0.1f);  // Dark brown
    // Top border
    glPushMatrix();
    glTranslatef(-5.0f, 3.1f, -2.0f);
    glScalef(0.15f, 0.1f, 2.1f);
    glutSolidCube(1.0f);
    glPopMatrix();
    // Bottom border
    glPushMatrix();
    glTranslatef(-5.0f, 0.9f, -2.0f);
    glScalef(0.15f, 0.1f, 2.1f);
    glutSolidCube(1.0f);
    glPopMatrix();
    // Left border
    glPushMatrix();
    glTranslatef(-5.0f, 2.0f, -3.0f);
    glScalef(0.15f, 2.1f, 0.1f);
    glutSolidCube(1.0f);
    glPopMatrix();
    // Right border
    glPushMatrix();
    glTranslatef(-5.0f, 2.0f, -1.0f);
    glScalef(0.15f, 2.1f, 0.1f);
    glutSolidCube(1.0f);
    glPopMatrix();
}

// Draw a picture frame
void drawPictureFrame() {
    // Outer frame
    glPushMatrix();
    glColor3f(0.6f, 0.3f, 0.1f);
    glTranslatef(1.0f, 2.5f, -4.95f);
    glScalef(3.0f, 2.0f, 0.1f);
    glutSolidCube(1.0f);
    glPopMatrix();

    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, textures[7]);
    glPushMatrix();
    
    glColor3f(1.0f, 1.0f, 1.0f);
    glTranslatef(1.0f, 2.5f, -4.92f);
    
    glBegin(GL_QUADS);
    // Front face (z = +hd)
    glTexCoord2f(0.0f, 0.0f); glVertex3f(-1.4f, -0.9f, 0.025f);
    glTexCoord2f(1.0f, 0.0f); glVertex3f(1.4f, -0.9f, 0.025f);
    glTexCoord2f(1.0f, 1.0f); glVertex3f(1.4f, 0.9f, 0.025f);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(-1.4f, 0.9f, 0.025f);
    glEnd();

    glPopMatrix();
    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_TEXTURE_2D);
}

void drawTable() {
    // Draw the tabletop
    drawTexturedCube(textures[6], 2.0f, 0.35f, -4.25f, 3.0f, 0.1f, 1.5f);

    // Calculate the four corner positions of the table legs
    float x_positions[4] = { 0.8f, 3.2f, 0.8f, 3.2f }; // X-coordinates for bottom-left, bottom-right, top-left, top-right corners
    float z_positions[4] = { -4.65f, -4.65f, -3.85f, -3.85f }; // Corresponding Z-coordinates

    // Draw the four table legs
    for (int i = 0; i < 4; i++) {
        drawTexturedCube(textures[5], x_positions[i], -0.325f, z_positions[i], 0.1f, 1.25f, 0.1f);
    }
}

// Draw a chair
void drawChair() {

    // Draw the chair seat
    drawTexturedCube(textures[6], 2.0f, -0.3f, -3.0f, 1.0f, 0.1f, 0.9f);

    // Draw the chair backrest
    drawTexturedCube(textures[6], 2.0f, 0.2f, -2.6f, 1.0f, 1.0f, 0.1f);

    // Draw the chair legs
    float x_positions[4] = { 1.55f, 2.45f, 1.7f, 2.3f }; // X-coordinates for bottom-left, bottom-right, top-left, top-right corners
    float z_positions[4] = { -2.6f, -2.6f, -3.4f, -3.4f }; // Corresponding Z-coordinates

    // Draw the four chair legs
    for (int i = 0; i < 4; i++) {
        drawTexturedCube(textures[5], x_positions[i], -0.65f, z_positions[i], 0.1f, 0.6f, 0.1f);
    }
}

// Draw a circular carpet (on the XZ plane)
void drawCarpet() {
    
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, textures[2]);

    glPushMatrix();
    glColor3f(1.0f, 1.0f, 1.0f);

    // Position the carpet on the floor
    glTranslatef(1.8f, -0.94f, 1.0f);
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);  // Lay the carpet on the floor (XZ plane)

    GLUquadric* quad = gluNewQuadric();
    gluQuadricTexture(quad, GL_TRUE);
    gluQuadricNormals(quad, GLU_SMOOTH);

    // Draw a disk with radius 3 (adjust radius as needed)
    // The texture will map from the center (0,0) outward to (1,1)
    gluDisk(quad, 0.0, 3.0, 50, 1);

    gluDeleteQuadric(quad);
    glPopMatrix();

    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_TEXTURE_2D);

}

// Draw a bed
void drawBed() {
    // Bed frame
    drawTexturedCube(textures[5], -3.15f, -0.45f, -2.0f, 3.6f, 0.2f, 6.0f);
    // Headboard
    drawTexturedCube(textures[5], -3.15f, 0.3f, -4.9f, 3.6f, 1.5f, 0.2f);
    // Mattress
    drawTexturedCube(textures[3], -3.15f, -0.15f, -1.9f, 3.6f, 0.4f, 5.8f);

    // Draw bed legs
    float x_positions[2] = { -4.7f, -1.6f };
    float z_positions[2] = { -4.75f, 0.75f };
    for (int i = 0; i < 2; i++) {
        for (int j = 0; j < 2; j++) {
            drawTexturedCube(textures[5], x_positions[i], -0.75f, z_positions[j], 0.5f, 0.5f, 0.5f);
        }
    }
}

void drawquad(int y, int x1, int z1, int x2, int z2, int r, int a, int y2, int x3, int z3, int p) {
    GLUquadricObj* objCylinder = gluNewQuadric();
    int y1 = y + y2;
    if (z3 == 4) {
        glColor3ub(247, 186, 11);
        glEnable(GL_TEXTURE_2D);
        glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
        glBindTexture(GL_TEXTURE_2D, textures[4]);
        glBegin(GL_POLYGON);
        glTexCoord2f(0.1, 0.1); glVertex3f(-x1, y2, -z1);
        glTexCoord2f(0.9, 0.1); glVertex3f(x1, y2, -z1);
        glTexCoord2f(0.9, 0.9); glVertex3f(x2 + p, y1, -z2);
        glTexCoord2f(0.1, 0.9); glVertex3f(-x2 + p, y1, -z2);
        glEnd();
        glDisable(GL_TEXTURE_2D);
        glColor3ub(247, 186, 11);
    }
    else {
        glBegin(GL_QUADS);
        glVertex3f(-x1, y2, -z1);
        glVertex3f(x1, y2, -z1);
        glVertex3f(x2 + p, y1, -z2);
        glVertex3f(-x2 + p, y1, -z2);
        glEnd();
    }

    glBegin(GL_QUADS);

    glVertex3f(x1, y2, z1);
    glVertex3f(-x1, y2, z1);
    glVertex3f(-x1, y2, -z1);
    glVertex3f(x1, y2, -z1);

    glVertex3f(x1, y2, z1);
    glVertex3f(x1, y2, -z1);
    glVertex3f(x2 + p, y1, -z2);
    glVertex3f(x2 + p, y1, z2);


    glVertex3f(x2 + p, y1, z2);
    glVertex3f(-x2 + p, y1, z2);
    glVertex3f(-x2 + p, y1, -z2);
    glVertex3f(x2 + p, y1, -z2);

    glVertex3f(x1, y2, z1);
    glVertex3f(-x1, y2, z1);
    glVertex3f(-x2 + p, y1, z2);
    glVertex3f(x2 + p, y1, z2);

    glVertex3f(-x1, y2, -z1);
    glVertex3f(-x1, y2, z1);
    glVertex3f(-x2 + p, y1, z2);
    glVertex3f(-x2 + p, y1, -z2);

    glEnd();

    if (a > 0) {
        glColor3f(0.231, 0.208, 0.365);
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        glBegin(GL_QUADS);
        glLineWidth(6);
        glColor3f(0.3059, 0.435, 0.596);
        glVertex3f(x1, y2, z1);
        glVertex3f(-x1, y2, z1);
        glVertex3f(-x1, y2, -z1);
        glVertex3f(x1, y2, -z1);

        glVertex3f(x2, y1, z2);
        glVertex3f(-x2, y1, z2);
        glVertex3f(-x2, y1, -z2);
        glVertex3f(x2, y1, -z2);
        glEnd();
    }
}
void drawTyre() {
    glBegin(GL_POLYGON);
    glLineWidth(2);
    for (int i = 0; i < 360; i++)
    {
        glVertex3f(8 * cos(2 * M_PI * i / 360), 8 * sin(2 * M_PI * i / 360), 0);
    }
    glEnd();
}

void drawTyres() {
    glColor3f(0, 0, 0);

    // Draw the four tires
    glPushMatrix();
    glTranslatef(20, 20, -35);
    drawTyre();
    glPopMatrix();

    glPushMatrix();
    glTranslatef(-30, 20, -35);
    drawTyre();
    glPopMatrix();

    glPushMatrix();
    glTranslatef(20, 20, 35);
    drawTyre();
    glPopMatrix();

    glPushMatrix();
    glTranslatef(-30, 20, 35);
    drawTyre();
    glPopMatrix();
}

// Draw a car
void drawCar() {
    // Draw the car body
    glPushMatrix();
    glTranslatef(9.5, 48, 0);

    glScalef(0.8, 1, 1);
    drawquad(23, 53, 20, 38, 20, 0, 0, 0, 0, 0, 13);
    glPopMatrix();

    // Draw the car roof
    glPushMatrix();
    glTranslatef(0, 20, 0);
    glColor3f(1, 1, 1);
    drawquad(35, 50, 30, 50, 30, 0, 0, 0, 0, 0, 0);
    glPopMatrix();

    drawTyres();
}

// Draw a wardrobe
void drawWardrobe() {

    // Draw the wardrobe frame
    // Back frame of the wardrobe
    drawTexturedCube(textures[4], -4.9f, 1.05f, 3.0f, 0.1f, 4.0f, 3.0f);

    // Right-side frame
    drawTexturedCube(textures[4], -4.2f, 1.05f, 1.5f, 1.5f, 3.9f, 0.2f);

    // Left-side frame
    drawTexturedCube(textures[4], -4.2f, 1.05f, 4.5f, 1.5f, 3.9f, 0.2f);

    // Top frame
    drawTexturedCube(textures[4], -4.2f, 3.0f, 3.0f, 1.5f, 0.2f, 3.2f);

    // Bottom frame
    drawTexturedCube(textures[4], -4.2f, -0.9f, 3.0f, 1.5f, 0.2f, 3.2f);

    float doorWidth = 1.4f;
    float halfWidth = doorWidth / 2.0f;
    float doorHandleWidtch = halfWidth + 0.3f;

    // Door: Calculate rotated position
    float DoorX = -3.5f + sin(leftDoorAngle * M_PI / 180.0f) * halfWidth;
    float leftDoorZ = 4.4f - cos(leftDoorAngle * M_PI / 180.0f) * halfWidth;
    float rightDoorZ = 1.6f + cos(rightDoorAngle * M_PI / 180.0f) * halfWidth;

    // Door Handle: Calculate rotated position
    float DoorHandleX = -3.5f + sin(leftDoorAngle * M_PI / 180.0f) * doorHandleWidtch + 0.1 * cos(leftDoorAngle * M_PI / 180.0f);
    float leftDoorHandleZ = 4.4f - cos(leftDoorAngle * M_PI / 180.0f) * doorHandleWidtch + 0.1f * sin(leftDoorAngle * M_PI / 180.0f);
    float rightDoorHandleZ = 1.6f + cos(rightDoorAngle * M_PI / 180.0f) * doorHandleWidtch - 0.1f * sin(rightDoorAngle * M_PI / 180.0f);

    // Left door of the wardrobe
    glPushMatrix();
    glTranslatef(DoorX, 1.05f, leftDoorZ);
    glRotatef(-leftDoorAngle, 0.0f, 1.0f, 0.0f);  // Rotate the left door
    drawTexturedCube(textures[4], 0.0f, 0.0f, 0.0f, 0.1f, 3.75f, 1.4f);
    glPopMatrix();

    // Draw left door handle
    glPushMatrix();
    glTranslatef(DoorHandleX, 1.05f, leftDoorHandleZ);
    drawTexturedCube(textures[5], 0.0f, 0.0f, 0.0f, 0.05f, 0.3f, 0.2f);
    glPopMatrix();

    // Right door of the wardrobe
    glPushMatrix();
    glTranslatef(DoorX, 1.05f, rightDoorZ);
    glRotatef(rightDoorAngle, 0.0f, 1.0f, 0.0f);
    drawTexturedCube(textures[4], 0.0f, 0.0f, 0.0f, 0.1f, 3.75f, 1.4f);
    glPopMatrix();
    
    // Draw right door handle
    glPushMatrix();
    glTranslatef(DoorHandleX, 1.05f, rightDoorHandleZ);
    drawTexturedCube(textures[5], 0.0f, 0.0f, 0.0f, 0.05f, 0.3f, 0.2f);
    glPopMatrix();
}
void keyboard(unsigned char key, int x, int y) {
    switch (key) {
    case 'o':  // Press 'o' to open the wardrobe doors
        if (leftDoorAngle < 90.0f) leftDoorAngle += 5.0f;
        if (rightDoorAngle < 90.0f) rightDoorAngle += 5.0f;
        break;
    case 'c':  // Press 'c' to close the wardrobe doors
        if (leftDoorAngle > 0.0f) leftDoorAngle -= 5.0f;
        if (rightDoorAngle > 0.0f) rightDoorAngle -= 5.0f;
        break;
    case 'p':  // Pause or resume the animation
        isPaused = !isPaused;
        break;
    case 'i':  // Increase speed
        speedFactor += 0.1f;
        if (speedFactor > 5.0f) speedFactor = 5.0f;
        break;
    case 'd':  // Decrease speed
        speedFactor -= 0.1f;
        if (speedFactor < 0.1f) speedFactor = 0.1f;
        break;
    default:
        break;
    }
    glutPostRedisplay();
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // Set up the projection matrix
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0, (float)window_width / (float)window_height, 1.0, 100.0);

    // Switch back to the model-view matrix
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    gluLookAt(0.0f, 5.0f, 10.0f,
        0.0f, 1.0f, 0.0f,
        0.0f, 0.5f, 0.5f);

    glPushMatrix();
    glMatrixMode(GL_TEXTURE);
    glLoadIdentity();
    glMatrixMode(GL_MODELVIEW);
    glTranslatef(0.0f, 1.0f, 0.0f);

    // Rotate the scene
    glRotatef(angle_x, 1.0f, 0.0f, 0.0f); // Rotate around the X-axis
    glRotatef(angle_y, 0.0f, 1.0f, 0.0f); // Rotate around the Y-axis

    // Draw the floor, walls, carpet, bed, picture frame, table, chair, and wardrobe
    drawFloor();
    drawWall();
    drawCarpet();
    drawBed();
    drawPictureFrame();
    drawTable();
    drawChair();
    drawWardrobe();
    glPopMatrix();

    // Draw the rotating car
    // Define the center and radius of the circle
    float centerX = 1.8f;
    float centerY = -1.0f;
    float centerZ = 1.0f;
    float R = 2.0f;

    // Convert carTheta to radians for cos and sin
    float rad = -carTheta * M_PI / 180.0f;
    float carX = centerX + R * cos(rad);
    float carZ = centerZ + R * sin(rad);
    
    glPushMatrix();
    glMatrixMode(GL_TEXTURE);
    glLoadIdentity();
    glMatrixMode(GL_MODELVIEW);
    glTranslatef(0.0f, 1.0f, 0.0f);

    glRotatef(angle_x, 1.0f, 0.0f, 0.0f);
    glRotatef(angle_y, 0.0f, 1.0f, 0.0f);

    glTranslatef(carX, centerY, carZ);
    glRotatef(carTheta - 90, 0.0f, 1.0f, 0.0f);
    glScalef(0.007f, 0.007f, 0.007f);
    drawCar();

    glPopMatrix();

    glFlush();
    glutSwapBuffers();
}

void update(int value) {
    if (!isPaused) {
        // Update the angle if not paused
        carTheta += 2.0f * speedFactor;
        if (carTheta > 360.0f) {
            carTheta -= 360.0f;
        }
    }
    glutPostRedisplay();
    glutTimerFunc(16, update, 0);
}



// Window resizing
void reshape(int width, int height) {
    glViewport(0, 0, width, height);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0, (float)width / (float)height, 1.0, 100.0);
    glMatrixMode(GL_MODELVIEW);
}

// Mouse button press
void mouse(int button, int state, int x, int y) {
    if (button == GLUT_LEFT_BUTTON) {
        if (state == GLUT_DOWN) {
            is_mouse_dragging = true;
            last_mouse_x = x;
            last_mouse_y = y;
        }
        else if (state == GLUT_UP) {
            is_mouse_dragging = false;
        }
    }
}

// Mouse dragging
void motion(int x, int y) {
    if (is_mouse_dragging) {
        int dx = x - last_mouse_x;
        int dy = y - last_mouse_y;

        angle_x += dy * 0.5f;  // Vertical dragging affects X-axis rotation
        angle_y += dx * 0.5f;  // Horizontal dragging affects Y-axis rotation

        last_mouse_x = x;
        last_mouse_y = y;

        glutPostRedisplay();
    }
}

void init() {
    glEnable(GL_DEPTH_TEST);
    glClearColor(0.2f, 0.2f, 0.2f, 1.0f);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    setTexture();
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_RGB | GLUT_DOUBLE | GLUT_DEPTH);
    glutInitWindowSize(window_width, window_height);
    glutCreateWindow("3D Room Moddelling");

    init();
    setupSunlight();

    glutKeyboardFunc(keyboard);
    glutTimerFunc(0, update, 0); 
    glutMouseFunc(mouse);    
    glutMotionFunc(motion);  
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    
    
    glutMainLoop();
    return 0;
}