#include <GL/glut.h>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <vector>
#include <string>

// ------ Configuración inicial ------
int windowWidth = 1000;
int windowHeight = 300;

struct Body {
	std::string nombre;
	float baseColor[3];    // color base RGB (0..1)
	float radio;          // radio relativo para dibujar
	float xOffset;         // desplazamiento en X desde el origen (se dibuja en línea)
	bool hidden = false;   // si está "desaparecido" (se pinta de negro)
	std::string info;      // info a imprimir al seleccionarlo
	int id;                // id para selección
};

// Lista de cuerpos: Sol (id=1) ... Neptuno (id=9)
std::vector<Body> cuerpos;

// id del objeto seleccionado actualmente, inicializado en cero
int selectedID = 0;

// buffer para selección
const int PICK_BUFFER_SIZE = 512;

//función para escribir texto
void drawBitmapText(const char *text, float x, float y) {
	glRasterPos2f(x, y);
	for (const char* c = text; *c != '\0'; ++c)
		glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);
}

// Dibujamos un círculo en el origen con radio r, igual que en la gráfica de pastel
void drawCircle(float r, int segments = 64) {
	glBegin(GL_TRIANGLE_FAN);
	glVertex2f(0.0f, 0.0f);
	for (int i = 0; i <= segments; ++i) {
		float theta = 2.0f * 3.14159265358979323846f * float(i) / float(segments);
		float x = r * cosf(theta);
		float y = r * sinf(theta);
		glVertex2f(x, y);
	}
	glEnd();
}

// Anillo de Saturno
void drawSaturnRing(float rOuter, float rInner, int segments = 64) {
	// Anillo con tri strips
	glBegin(GL_TRIANGLE_STRIP);
	for (int i = 0; i <= segments; ++i) {
		float theta = 2.0f * 3.14159265358979323846f * float(i) / float(segments);
		float x1 = rOuter * cosf(theta), y1 = rOuter * sinf(theta);
		float x2 = rInner * cosf(theta), y2 = rInner * sinf(theta);
		glVertex2f(x1, y1);
		glVertex2f(x2, y2);
	}
	glEnd();
}

// Devuelve índice en vector bodies a partir de id (1..9), o -1 si no existe
int findBodyIndexByID(int id) {
	for (size_t i = 0; i < cuerpos.size(); ++i) if (cuerpos[i].id == id) return (int)i;
	return -1;
}

// Imprime en consola la información del cuerpo con id
void printBodyInfo(int id) {
	int idx = findBodyIndexByID(id);
	if (idx < 0) return;
	printf("Has seleccionado: %s\n", cuerpos[idx].nombre.c_str());
	if (!cuerpos[idx].info.empty()) {
		printf("Info: %s\n", cuerpos[idx].info.c_str());
	}
}

// ------- Renderizado de la escena -------
//Dibujamos todo en el origen para más facilidad y de ahí lo trasladamos a la posición requerida.
//En modo selección hay que asignar nombres con glLoadName / glPushName.
void renderScene(bool selectionMode = false) {
	// fija la matriz modelo
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
	
	for (size_t i = 0; i < cuerpos.size(); ++i) {
		const Body &b = cuerpos[i];
		
		// Asignar nombre para selección
		if (selectionMode) {
			glLoadName(b.id);
		}
		
		glPushMatrix();
		glTranslatef(b.xOffset, 0.0f, 0.0f); // mover en X
		
		// Si está hidden -> color negro
		float cR = b.hidden ? 0.0f : b.baseColor[0];
		float cG = b.hidden ? 0.0f : b.baseColor[1];
		float cB = b.hidden ? 0.0f : b.baseColor[2];
		
		// Dibujo especial para el sol con anillos de color
		if (b.nombre == "Sol") {
			float warm1[3] = {1.0f, 0.85f, 0.2f};
			float warm2[3] = {1.0f, 0.6f, 0.1f};
			float warm3[3] = {1.0f, 0.4f, 0.0f};
			//Posicionamos el centro del sol
			glColor3f(cR * warm1[0], cG * warm1[1], cB * warm1[2]);
			drawCircle(b.radio);
			//Posicionamos los anillos que acompletan al sol
			glColor3f(cR * warm2[0], cG * warm2[1], cB * warm2[2]);
			drawCircle(b.radio * 0.75f);
			glColor3f(cR * warm3[0], cG * warm3[1], cB * warm3[2]);
			drawCircle(b.radio * 0.45f);
		} else if (b.nombre == "Saturno") {
			//Cuerpo
			glColor3f(cR, cG, cB);
			drawCircle(b.radio);
			//hacemos el anillo
			glPushMatrix();
			glRotatef(15.0f, 0.0f, 0.0f, 1.0f);
			glColor3f(0.8f * cR, 0.7f * cG, 0.5f * cB);
			drawSaturnRing(b.radio * 1.6f, b.radio * 1.1f);
			glPopMatrix();
		} else if (b.nombre == "Tierra") {
			//Si es tierra...
			glColor3f(cR, cG, cB);
			drawCircle(b.radio);
			//Elipses para simular los continentes
			glColor3f(0.1f * cR, 0.9f * cG, 0.1f * cB);
			glPushMatrix();
			glTranslatef(-b.radio*0.25f, b.radio*0.15f, 0.0f);
			drawCircle(b.radio*0.25f, 20);
			glPopMatrix();
			glPushMatrix();
			glTranslatef(b.radio*0.2f, -b.radio*0.1f, 0.0f);
			drawCircle(b.radio*0.18f, 18);
			glPopMatrix();
		} else {
			//resto de planetas
			glColor3f(cR, cG, cB);
			drawCircle(b.radio);
		}
		
		glPopMatrix();
	}
}

// ------- Funciones de selección -------
void processHits(GLint hits, GLuint buffer[]) {
	if (hits <= 0) {
		//cuántos objetos se detectaron por debajo del cursor
		selectedID = 0;
		printf("No estás seleccionando ninguna parte (fondo o vacío)\n");
		return;
	}
	
	// Cada registro en buffer tiene este formato:
	// [#names, minZ, maxZ, name1, name2, ...]
	// Queremos escoger el hit con menor minZ (más cercano).
	GLuint *ptr = buffer; //apuntador al inicio del buffer
	GLuint minZ = 0xFFFFFFFF;
	int chosenID = 0;
	
	for (int i = 0; i < hits; ++i) {
		GLuint names = *ptr; ptr++;
		GLuint z1 = *ptr; ptr++;
		GLuint z2 = *ptr; ptr++;
		// el primer nombre de la pila (o el último, dependiendo de push/load). En nuestro caso solo cargamos un nombre por objeto.
		GLuint nombre = 0;
		if (names > 0) {
			nombre = *ptr; // primer name
		}
		// Avanzar al siguiente registro
		ptr += names;
		
		if (z1 < minZ) {
			minZ = z1;
			chosenID = (int)nombre;
		}
	}
	
	selectedID = chosenID;
	if (selectedID == 0) {
		printf("No estás seleccionando ninguna parte (registro sin nombre)\n");
	} else {
		printBodyInfo(selectedID);
	}
}
//cuando ya se hizo click derecho
void pickObjects(int x, int y) {
	GLuint selectBuf[PICK_BUFFER_SIZE];
	GLint hits;
	GLint viewport[4];
	
	glGetIntegerv(GL_VIEWPORT, viewport);
	
	glSelectBuffer(PICK_BUFFER_SIZE, selectBuf);
	glRenderMode(GL_SELECT);
	
	glInitNames();
	glPushName(0); // siempre debe haber algo en la pila
	
	// Modificamos la proyección para limitar a una pequeña ventana alrededor del cursor
	glMatrixMode(GL_PROJECTION);
	glPushMatrix();
	glLoadIdentity();
	
	// y de GLUT está invertido respecto a la esquina inferior, por eso:
	gluPickMatrix((GLdouble)x, (GLdouble)(viewport[3] - y), 5.0, 5.0, viewport);
	// Mantener la misma proyección ortográfica que usamos para dibujo normal
	// Definimos la proyección ortográfica para el área de dibujo
	float halfH = 1.5f; // rango vertical
	float aspect = (float)windowWidth / (float)windowHeight;
	float halfW = halfH * aspect;
	glOrtho(-halfW, halfW, -halfH, halfH, -10.0, 10.0);
	
	// Renderizar en modo selección
	renderScene(true);
	
	// Restaurar proyección
	glPopMatrix();
	glMatrixMode(GL_MODELVIEW);
	
	// Volver a modo render y obtener hits
	hits = glRenderMode(GL_RENDER);
	processHits(hits, selectBuf);
}
/////////////////////////////////////////////////////////

//llamado de funciones
void display() {
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f); // fondo negro
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	
	// Proyección ortográfica simple que encuadre todos los cuerpos alineados
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	float halfH = 1.5f;
	float aspect = (float)windowWidth / (float)windowHeight;
	float halfW = halfH * aspect;
	glOrtho(-halfW, halfW, -halfH, halfH, -10.0, 10.0);
	
	// Dibujar la escena normal
	renderScene(false);
	
	//proyectamos el texto
	const char *title = "sistema solar";
	/*int len = (int)strlen(title);*/
	int pixelWidth = glutBitmapLength(GLUT_BITMAP_HELVETICA_18, (const unsigned char*)title);
	
	// Convertir pixelWidth a coordenadas ortográficas:
	// Calculamos ancho en unidades de ventana usando la relación ventana->pixel
	float worldWidth = (halfW * 2.0f);
	float worldPerPixel = worldWidth / (float)windowWidth;
	float textWorldWidth = pixelWidth * worldPerPixel;
	float xText = -textWorldWidth / 2.0f;
	float yText = -halfH + 0.05f; // un poco arriba de la esquina inferior
	
	glColor3f(0.0f, 1.0f, 0.0f);
	glRasterPos2f(xText, yText);
	for (const char* c = title; *c != '\0'; ++c)
		glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);
	
	glutSwapBuffers();
}

void reshape(int w, int h) {
	windowWidth = w;
	windowHeight = h;
	glViewport(0, 0, w, h);
	glutPostRedisplay();
}

void mouse(int button, int state, int x, int y) {
	// Detectar click derecho para selección
	if (button == GLUT_RIGHT_BUTTON && state == GLUT_DOWN) {
		pickObjects(x, y);
	}
}

// Teclas: 'x' para desaparecer, 'r' para restaurar
void keyboard(unsigned char key, int x, int y) {
	if (selectedID == 0) {
		if (key == 'x' || key == 'r') {
			printf("No hay ningún planeta seleccionado. Selecciona uno con click derecho.\n");
		}
		return;
	}
	
	int idx = findBodyIndexByID(selectedID);
	if (idx < 0) {
		printf("ID seleccionado inválido.\n");
		return;
	}
	
	Body &b = cuerpos[idx];
	//si presionamos la x...
	if (key == 'x') {
		if (b.nombre == "Sol") {
			printf("No puedes desaparecer el Sol.\n");
			return;
		}
		if (b.hidden) {
			printf("%s ya estaba desaparecido. Primero restauralo con 'r' antes de ocultarlo de nuevo.\n", b.nombre.c_str());
			return;
		}
		b.hidden = true;
		printf("Acabas de desaparecer: %s\n", b.nombre.c_str());
		glutPostRedisplay();
	} else if (key == 'r') {
		//si se presiona r
		if (b.nombre == "Sol") {
			printf("El Sol no necesita ser restaurado.\n");
			return;
		}
		if (!b.hidden) {
			//si un planeta NO está oculto...
			printf("%s no está desaparecido (no puedes restaurar algo que no se ocultó).\n", b.nombre.c_str());
			return;
		}
		b.hidden = false;
		//si un planeta SÍ está oculto...
		printf("Has restaurado: %s\n", b.nombre.c_str());
		glutPostRedisplay();
	} 
}

// ------- Inicialización de datos -------
void initBodies() {
	cuerpos.clear();
	// Colocaremos los cuerpos en línea de izquierda a derecha
	// Para simplificar, usamos unidades relativas y escala para que quepan en la ventana
	// id 1..9
	float startX = -4.0f;       // punto inicial
	float spacing = 1.0f;       // separación entre centros (ajustar según radios)
	// Radios relativos (aproximados visualmente, no a escala real)
	cuerpos.push_back({"Sol",    {1.0f, 1.0f, 0.4f}, 0.45f, startX + 0.0f*spacing, false, "Estrella central del sistema solar", 1});
	cuerpos.push_back({"Mercurio",{0.6f, 0.6f, 0.6f}, 0.09f, startX + 1.0f*spacing, false, "Mercurio: planeta rocoso cercano al Sol", 2});
	cuerpos.push_back({"Venus",  {0.9f, 0.7f, 0.3f}, 0.12f, startX + 2.0f*spacing, false, "Venus: planeta con atmosfera densa y nubes", 3});
	cuerpos.push_back({"Tierra", {0.2f, 0.5f, 1.0f}, 0.14f, startX + 3.0f*spacing, false, "Tierra: nuestro planeta", 4});
	cuerpos.push_back({"Marte",  {0.9f, 0.3f, 0.2f}, 0.11f, startX + 4.0f*spacing, false, "Marte: planeta rojo, superficie rocosa", 5});
	cuerpos.push_back({"Júpiter",{0.95f,0.8f,0.6f}, 0.30f, startX + 5.0f*spacing, false, "Júpiter: el planeta mas grande del sistema solar", 6});
	cuerpos.push_back({"Saturno",{0.95f,0.85f,0.6f}, 0.25f, startX + 6.0f*spacing, false, "Saturno: famoso por sus anillos", 7});
	cuerpos.push_back({"Urano",  {0.6f, 0.9f, 0.95f},0.18f, startX + 7.0f*spacing, false, "Urano: gigante helado", 8});
	cuerpos.push_back({"Neptuno",{0.2f, 0.35f,0.85f},0.17f, startX + 8.0f*spacing, false, "Neptuno: gigante azul, es mas alejado del sol", 9});
}

// ------- main -------
int main(int argc, char** argv) {
	glutInit(&argc, argv);
	glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
	glutInitWindowSize(windowWidth, windowHeight);
	glutInitWindowPosition(100, 100);
	glutCreateWindow("Practica 4");
	
	initBodies();
	
	glutDisplayFunc(display);
	glutReshapeFunc(reshape);
	glutMouseFunc(mouse);
	glutKeyboardFunc(keyboard);
	
	// Habilitar suavizado simple
	glEnable(GL_POINT_SMOOTH);
	glEnable(GL_LINE_SMOOTH);
	
	glutMainLoop();
	return 0;
}
