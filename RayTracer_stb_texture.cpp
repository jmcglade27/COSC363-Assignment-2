#include <iostream>
#include <cmath>
#include <vector>
#include <glm/glm.hpp>
#include "Sphere.h"
#include "SceneObject.h"
#include "Ray.h"
#include "Plane.h"
#include "stb_texture.h"
#include <GL/freeglut.h>

using namespace std;

const bool ANTI_ALIASING = true;

const int AA_SAMPLES = 2;
const int FLOOR = 0;
const int CEILING = 1;
const int BACK_WALL = 2;
const int LEFT_WALL = 3;
const int RIGHT_WALL = 4;
const int FRONT_WALL = 5;
const int MIRROR = 6;
const int TRANSPARENT_SPHERE = 7;
const float EDIST = 40.0;
const int NUMDIV = 500;
const int MAX_STEPS = 5;
const float XMIN = -20.0;
const float XMAX = 20.0;
const float YMIN = -20.0;
const float YMAX = 20.0;

vector<SceneObject*> sceneObjects;
STBTexture texture;

glm::vec3 trace(Ray ray, int step) {
	glm::vec3 backgroundCol(0);
	glm::vec3 lightPos1(10, 35, -60);
	glm::vec3 lightPos2(-18, 25, -95);
	glm::vec3 color(0);
	SceneObject* obj;
	ray.closestPt(sceneObjects);
	if (ray.index == -1) {
		return backgroundCol;
	}
	obj = sceneObjects[ray.index];
	if (ray.index == FLOOR) {
		float x1 = -35, x2 = 35;
		float z1 = -55, z2 = -145;
		float texcoords = (ray.hit.x - x1) / (x2 - x1);
		float texcoordt = (ray.hit.z - z1) / (z2 - z1);
		if (texcoords > 0 && texcoords < 1 && texcoordt > 0 && texcoordt < 1) {
			color = texture.getColorAt(texcoords, texcoordt);
			obj->setColor(color);
		} 
		else {
			int ix = (int)(ray.hit.x / 8);
			int iz = (int)(ray.hit.z / 8);
			int k = (ix + iz) % 2;
			if (k == 0) {
				obj->setColor(glm::vec3(0.8, 0.8, 0.8));
			}
			else {
				obj->setColor(glm::vec3(0.2, 0.2, 0.2));
			}
		}
	}
	color = obj->lighting(lightPos1, -ray.dir, ray.hit);
	color += 0.5f * obj->lighting(lightPos2, -ray.dir, ray.hit);
	glm::vec3 lightVec = lightPos1 - ray.hit;
	Ray shadowRay(ray.hit + 0.01f * lightVec, lightVec);
	shadowRay.closestPt(sceneObjects);
	float lightDist = glm::length(lightVec);
	if (shadowRay.index > -1 && shadowRay.dist < lightDist) {
		if (shadowRay.index == TRANSPARENT_SPHERE) {
			color = 0.55f * color + 0.45f * obj->getColor();
		} 
		else {
			color = 0.2f * obj->getColor();
		}
	}
	if (ray.index == TRANSPARENT_SPHERE && step < MAX_STEPS) {
		Ray transparentRay(ray.hit + 0.1f * ray.dir, ray.dir);
		glm::vec3 transparentColor = trace(transparentRay, step + 1);
		color = 0.35f * color + 0.65f * transparentColor;
	}
	if (obj->isReflective() && step < MAX_STEPS) {
		float rho = obj->getReflectionCoeff();
		glm::vec3 normalVec = obj->normal(ray.hit);
		glm::vec3 reflectedDir = glm::reflect(ray.dir, normalVec);
		Ray reflectedRay(ray.hit + 0.1f * reflectedDir, reflectedDir);
		glm::vec3 reflectedColor = trace(reflectedRay, step + 1);
		color = color + rho * reflectedColor;
	}
	return glm::vec3(min(color.r, 1.0f), min(color.g, 1.0f), min(color.b, 1.0f));
}

void display() {
	float xp, yp;
	float cellX = (XMAX - XMIN) / NUMDIV;
	float cellY = (YMAX - YMIN) / NUMDIV;
	glClear(GL_COLOR_BUFFER_BIT);
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
	glBegin(GL_QUADS);
	glm::vec3 eye(0., 0., 0.);
	for (int i = 0; i < NUMDIV; i++) {
		xp = XMIN + i * cellX;
		for (int j = 0; j < NUMDIV; j++) {
			yp = YMIN + j * cellY;
			glm::vec3 col(0);
			if (ANTI_ALIASING) {
				for (int a = 0; a < AA_SAMPLES; a++) {
					for (int b = 0; b < AA_SAMPLES; b++) {
						float dx = (a + 0.5f) / AA_SAMPLES;
						float dy = (b + 0.5f) / AA_SAMPLES;
						glm::vec3 dir(xp + dx * cellX, yp + dy * cellY, -EDIST);
						Ray ray(eye, dir);
						col += trace(ray, 1);
					}
				}
				col = col / float(AA_SAMPLES * AA_SAMPLES);
			}
			else {
				glm::vec3 dir(xp + 0.5f * cellX, yp + 0.5f * cellY, -EDIST);
				Ray ray(eye, dir);
				col = trace(ray, 1);
			}
			glColor3f(col.r, col.g, col.b);
			glVertex2f(xp, yp);
			glVertex2f(xp + cellX, yp);
			glVertex2f(xp + cellX, yp + cellY);
			glVertex2f(xp, yp + cellY);
		}
	}
	glEnd();
	glFlush();
}

void initialize() {
	glMatrixMode(GL_PROJECTION);
	gluOrtho2D(XMIN, XMAX, YMIN, YMAX);
	glClearColor(0, 0, 0, 1);

	Plane *floor = new Plane(glm::vec3(-40, -15, -40), glm::vec3(40, -15, -40), glm::vec3(40, -15, -160), glm::vec3(-40, -15, -160));
	floor->setColor(glm::vec3(0.8, 0.8, 0.8));
	floor->setSpecularity(false);

	Plane *ceiling = new Plane(glm::vec3(-40, 25, -160), glm::vec3(40, 25, -160), glm::vec3(40, 25, -40), glm::vec3(-40, 25, -40));
	ceiling->setColor(glm::vec3(0.15, 0.15, 0.25));
	ceiling->setSpecularity(false);

	Plane *back = new Plane(glm::vec3(-40, -15, -160), glm::vec3(40, -15, -160), glm::vec3(40, 25, -160), glm::vec3(-40, 25, -160));
	back->setColor(glm::vec3(0.25, 0.35, 0.7));

	Plane *left = new Plane(glm::vec3(-40, -15, -160), glm::vec3(-40, 25, -160), glm::vec3(-40, 25, -40), glm::vec3(-40, -15, -40));
	left->setColor(glm::vec3(0.7, 0.25, 0.25));

	Plane *right = new Plane(glm::vec3(40, -15, -40), glm::vec3(40, 25, -40), glm::vec3(40, 25, -160), glm::vec3(40, -15, -160));
	right->setColor(glm::vec3(0.25, 0.7, 0.25));

	Plane *mirror = new Plane(glm::vec3(-15, -10, -145), glm::vec3(15, -10, -145), glm::vec3(15, 15, -145), glm::vec3(-15, 15, -145));
	mirror->setColor(glm::vec3(0.2, 0.2, 0.25));
	mirror->setReflectivity(true, 0.8);

	Sphere *transparentSphere = new Sphere(glm::vec3(-10, -5, -85), 8);
	transparentSphere->setColor(glm::vec3(0.7, 0.9, 1.0));
	transparentSphere->setShininess(80);
	transparentSphere->setReflectivity(true, 0.15);

	Sphere *redSphere = new Sphere(glm::vec3(12, -8, -95), 7);
	redSphere->setColor(glm::vec3(0.8, 0.1, 0.1));

	Sphere *blueSphere = new Sphere(glm::vec3(0, -9, -120), 6);
	blueSphere->setColor(glm::vec3(0.1, 0.1, 0.8));
	blueSphere->setReflectivity(true, 0.5);

	sceneObjects.push_back(floor);
	sceneObjects.push_back(ceiling);
	sceneObjects.push_back(back);
	sceneObjects.push_back(left);
	sceneObjects.push_back(right);
	sceneObjects.push_back(mirror);
	sceneObjects.push_back(transparentSphere);
	sceneObjects.push_back(redSphere);
	sceneObjects.push_back(blueSphere);
	texture = STBTexture("Flowers.jpg");
}

int main(int argc, char *argv[]) {
	glutInit(&argc, argv);
	glutInitDisplayMode(GLUT_SINGLE | GLUT_RGB );
	glutInitWindowSize(500, 500);
	glutInitWindowPosition(20, 20);
	glutCreateWindow("Raytracing");
	glutDisplayFunc(display);
	initialize();
	glutMainLoop();
	return 0;
}