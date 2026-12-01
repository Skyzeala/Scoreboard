
/*
    TODO:
    custom team colors
    ball physics
    refactor code
    new set, store set, set saving conflict management

*/

/*
    how set storage and navigation might work
    resetScore sets both score values to 0, but does not change anything else about the set
    discardSet removes the set from the list and the displayed set changes to the next lowest populated item in the list
        if no sets exist, create a new default set at set value 1 (index 0) and displays it
    resetSets wipes all sets data and creates a default set at value 1 and displays it
    saveSet pauses the timer, creates a new set with the same team names and colors at the next index if available, and displays the new set
    loadSet loads the colors, team names, and score data of a selected set

*/

#define GLUT_BUILDING_LIB
#define GL_GLEXT_PROTOTYPES

#include "utilities.h"
#include "interface.h"
#include "set.h"
#include "sphere.h"
#include "text.h"

#include <ctime>
#include <vector>
#include <cmath>


using namespace std;

//initial window dimensions and reference coordinates
int WINDOW_WIDTH = 960;
int WINDOW_HEIGHT = 540;

//create a grid for easily lining up elements on screen
const int columns = 18;
const int rows = 18;
int column[columns+1];
int row[rows+1];
int margin = WINDOW_WIDTH/160;

bool fullScreen = false;

//OpenGL and GLUT setup functions
void displayCB();
void mouseCB(int button, int state, int mousex, int mousey);
void motionCB(int posx, int posy);
void keyboardCB(unsigned char key, int mousex, int mousey);
void timeCB(int value);
void reshapeCanvas(int width, int height);

void * font = GLUT_STROKE_MONO_ROMAN;
GLuint font1;
string paperMonoReg = "Fonts/paper-mono-font/PaperMonoRegular-DY6r0.ttf";
string hinaMingChaoReg = "Fonts/hina-ming-chao/Hina-Mincho-Regular.ttf";
//GLuint font2;

int mousePositionX;
int mousePositionY;
double mouseScaleX;
double mouseScaleY;
bool mousePressed;
vector<Button> homeScreenButtons;
vector<Button> editScreenButtons;

ProgramState programState = HomeScreen;

vector<Set> game;

Color accentColor;
Color team1Color;
Color team2Color;

char inputString[STRING_MAX + 1];
int textBoxIndex = 0;

unsigned int setNumber = 1;
unsigned int setToLoad = 1;

Sphere gameBall;



//initialize the scoreboard for first use, set up the first Set object
void init();
//init functions
void createButtons();
void initColumnsAndRows();

//visual program state screens
void displayHomeScreen();
void displaySettings();
void displayTextBox();

//drawing functions
void drawString(float posx, float posy, float size, char * str, FontStyle style);

void drawButton(float startx, float starty, float endx, float endy, Color &color);
void drawButton(Button &button);
void drawGrid();

//button action functions, calls set functions
void incrementScore1();
void incrementScore2();
void decrementScore1();
void decrementScore2();
void resetScore();

//state manipulation of the program
void stateToEditTeam1();
void stateToEditTeam2();
void stateToEditSetNum();
void discardInput();
void saveInput();
void saveSet();
void loadSet();
void discardSet();
void resetSets();

void fullScreenProgram();
void windowProgram();


int main(int argc, char *argv[])
{
    mouseScaleX = 1;
    mouseScaleY = 1;
    
    glutInit(&argc, argv);          //initialize GLUT
    glutInitWindowSize(WINDOW_WIDTH, WINDOW_HEIGHT); //make a window
    glutInitWindowPosition(300,100);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA | GLUT_DEPTH);

    //glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, WINDOW_WIDTH, 0, WINDOW_HEIGHT);
    //glMatrixMode(GL_MODELVIEW);

    int scoreWindow = glutCreateWindow("Scoreboard"); //name the new window "Scoreboard"

    glutDisplayFunc(displayCB);	
    glutReshapeFunc(reshapeCanvas);
    glutMouseFunc(mouseCB);
    glutKeyboardFunc(keyboardCB);
    glutTimerFunc(1000, timeCB, 0);
    glutPassiveMotionFunc(motionCB);
    
    init();
    
    glutMainLoop();

    if (scoreWindow == 1)
        timeCB(1);

    return 0;
}

void displayCB()
{
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    switch (programState)
    {
        case HomeScreen: displayHomeScreen();
            break;
        case Settings: displaySettings();
            break;
        default:
            displayTextBox();
    }
}

void displayHomeScreen()
{
    time_t currTime = time(0);
    struct tm timeStruct;
    char fullscreen[STRING_MAX];
    if (fullScreen)
        strcpy(fullscreen,"] [");
    else
        strcpy(fullscreen,"[ ]");
    char settings[STRING_MAX] = "*";
    char timeStr[STRING_MAX];
    char team1Name[STRING_MAX];
    char team2Name[STRING_MAX];
    char score1[STRING_MAX];
    char score2[STRING_MAX];
    char plus[STRING_MAX] = "+";
    char minus[STRING_MAX] = "-";
    char set[STRING_MAX];
    char saveSet[STRING_MAX] = "Save";
    char discardSet[STRING_MAX] = "Discard";
    string scoreboardENG = "Scoreboard";
    string scoreboardJP = "\u30B9\u30B3\u30A2\u30DC\u30FC\u30C9"; //scoreboard in japanese katakana
    game[setNumber - 1].getTeam1Name(team1Name);
    game[setNumber - 1].getTeam2Name(team2Name);
    toString(game[setNumber - 1].getScore1(), score1);
    toString(game[setNumber - 1].getScore2(), score2);
    toString(setNumber, set);
    timeStruct = *localtime(&currTime);
    strftime(timeStr, STRING_MAX, "%I:%M:%S", &timeStruct);

    game[setNumber - 1].paintBg();

    //drawGrid();

    for (unsigned int i = 0; i < homeScreenButtons.size(); i++)
    {
        drawButton(homeScreenButtons[i]);
    }

    game[setNumber - 1].useTextColor();

    Color textColor = game[setNumber - 1].getTextColor();
    
    Text::draw(hinaMingChaoReg, 33, column[1]+margin*8, row[1]+margin*2+2, scoreboardENG, 
               WINDOW_WIDTH, WINDOW_HEIGHT, textColor);
    Text::draw(hinaMingChaoReg, 33, column[13]+margin*3, row[1]+margin*2+2, scoreboardJP, 
               WINDOW_WIDTH, WINDOW_HEIGHT, textColor);


    Text::draw(paperMonoReg, 30, column[0]+margin+4, row[1]+margin*2-2, fullscreen, 
               WINDOW_WIDTH, WINDOW_HEIGHT, textColor);
    Text::draw(paperMonoReg, 50, column[7]+margin*2-4, row[1]+margin*2+2, timeStr, 
               WINDOW_WIDTH, WINDOW_HEIGHT, textColor);
    Text::draw(paperMonoReg, 50, column[17]+margin+2, row[1]+margin*2, settings, 
               WINDOW_WIDTH, WINDOW_HEIGHT, textColor);

    //drawString(column[0]+margin*2-1, row[1]+margin+2, 20, fullscreen, Regular);
    //drawStringU(column[0]+margin*2-1, row[1]+margin+2, WINDOW_WIDTH, WINDOW_HEIGHT, fullscreen, font1);
    //drawString(column[7]-margin*3/2, row[2]-margin*2, 40, timeStr, Bold);
    //drawStringU(column[7]+margin*2-4, row[1]+margin*2+2, WINDOW_WIDTH, WINDOW_HEIGHT, timeStr, font1);
    
    //drawString(column[17]+2, row[2]-margin*2+2, 56, settings, Bold);

    Text::draw(hinaMingChaoReg, 40, column[2]+margin*2, row[5]-margin*3, team1Name, 
               WINDOW_WIDTH, WINDOW_HEIGHT, textColor);
    Text::draw(hinaMingChaoReg, 40, column[10]+margin*2, row[5]-margin*3, team2Name, 
               WINDOW_WIDTH, WINDOW_HEIGHT, textColor);

    //drawString(column[2]+margin, row[5]-margin*3, 25, team1Name, BoldItalic);
    //drawString(column[10]+margin, row[5]-margin*3, 25, team2Name, BoldItalic);

    Text::draw(paperMonoReg, 317, column[2], row[12]+margin, score1, 
               WINDOW_WIDTH, WINDOW_HEIGHT, textColor);
    Text::draw(paperMonoReg, 317, column[10], row[12]+margin, score2, 
               WINDOW_WIDTH, WINDOW_HEIGHT, textColor);

    //drawString(column[2], row[12]+margin, 222, score1, Heavy);
    //drawString(column[10], row[12]+margin, 222, score2, Heavy);

    Text::draw(paperMonoReg, 85, column[8]+margin*2, row[8], set, 
               WINDOW_WIDTH, WINDOW_HEIGHT, textColor);

    //drawString(column[8]+margin*2, row[8], 60, set, Bold);

    Text::draw(hinaMingChaoReg, 38, column[8]+margin*4, row[11]-margin*3, saveSet, 
               WINDOW_WIDTH, WINDOW_HEIGHT, textColor);
    Text::draw(hinaMingChaoReg, 29, column[8]+margin*3, row[13]-margin*3, discardSet, 
               WINDOW_WIDTH, WINDOW_HEIGHT, textColor);

    //drawString(column[8]+margin*3, row[11]-margin*3, 25, saveSet, Regular);
    //drawString(column[8]+margin*2, row[13]-margin*4, 17, discardSet, Regular);

    Text::draw(paperMonoReg, 50, column[3]+margin*2, row[14]+margin*2, minus, 
               WINDOW_WIDTH, WINDOW_HEIGHT, textColor);
    Text::draw(paperMonoReg, 50, column[6]+margin*2, row[14]+margin*2, plus, 
               WINDOW_WIDTH, WINDOW_HEIGHT, textColor);
    Text::draw(paperMonoReg, 50, column[11]+margin*2, row[14]+margin*2, minus, 
               WINDOW_WIDTH, WINDOW_HEIGHT, textColor);
    Text::draw(paperMonoReg, 50, column[14]+margin*2, row[14]+margin*2, plus, 
               WINDOW_WIDTH, WINDOW_HEIGHT, textColor);

    //drawString(column[3]+margin*3, row[14]+margin*2-2, 25, minus, Bold);
    //drawString(column[6]+margin*3, row[14]+margin*2-2, 25, plus, Bold);
    //drawString(column[11]+margin*3, row[14]+margin*2-2, 25, minus, Bold);
    //drawString(column[14]+margin*3, row[14]+margin*2-2, 25, plus, Bold);
    
    gameBall.drawSphere(column[9], row[5]-margin*2.65, 165, WINDOW_WIDTH, WINDOW_HEIGHT);

    
    

    glutSwapBuffers();

}

void displaySettings()
{
    char str[STRING_MAX] = "not implemented";
    drawString(50,50, 20, str, Italic);
}

void displayTextBox()
{
    char underscore[STRING_MAX] = "_";
    char underscores[STRING_MAX] = "_ _ _ _ _ _ _ _ _ _ _ _ _ _ _";
    char editing[STRING_MAX] = "Editing";
    char team[STRING_MAX] = "team";
    char setNum[STRING_MAX] = "set number";
    char save[STRING_MAX] = "Save";
    char discard[STRING_MAX] = "Discard";
    char team1Name[STRING_MAX];
    char team2Name[STRING_MAX];
    game[setNumber - 1].getTeam1Name(team1Name);
    game[setNumber - 1].getTeam2Name(team2Name);
    
    game[setNumber - 1].paintBg();

    game[setNumber - 1].useTextColor();
    drawString(190, 50, 30, editing, Bold);
    if (programState == EditTeam1)
    {
        drawString(360, 50, 30, team, Bold);
        drawString(465, 50, 30, team1Name, Bold);
    }
    else if (programState == EditTeam2)
    {
        drawString(360, 50, 30, team, Bold);
        drawString(465, 50, 30, team2Name, Bold);
    }
    else if (programState == EditSetNum)
        drawString(360, 50, 30, setNum, Bold);

    //draw box for text to be entered into
    drawButton(15, 100, 785, 200, accentColor);

    //draw current input
    game[setNumber - 1].useTextColor();
    drawString(21, 165, 42, inputString, Bold);

    //text box underscores for user input spaces
    drawString(27, 177, 21, underscores, Regular);
    drawString(35, 177, 21, underscores, Regular);
    drawString(331, 177, 21, underscores, Regular);
    drawString(338, 177, 21, underscores, Regular);

    //highlight current index
    if (programState == EditTeam1)
        glColor3f(team1Color.r, team1Color.g, team1Color.b);
    else if (programState == EditTeam2)
        glColor3f(team2Color.r, team2Color.g, team2Color.b);
    drawString(30.2*(textBoxIndex + 1)-6, 172, 36, underscore, Bold);

    //draw discard and save buttons
    for (unsigned int i = 0; i < editScreenButtons.size(); i++)
    {
        drawButton(editScreenButtons[i]);
    }
    game[setNumber - 1].useTextColor();
    drawString(115, 300, 40, discard, Bold);
    drawString(540, 300, 40, save, Bold);

    glutSwapBuffers();
}

//button: left middle or right, state: up or down, mousex and mousey: the cursor position when the state changes
//coded with help from https://stackoverflow.com/questions/27276075/glut-mouse-button-down
void mouseCB(int button, int state, int mousex, int mousey) //window relative coordinates
{
    if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN)
    {
        mousePressed = true;
        for (unsigned int i = 0; (programState == HomeScreen) && i < homeScreenButtons.size(); i++)
        {
            if (homeScreenButtons[i].purpose == Clickable && homeScreenButtons[i].over(mousex * mouseScaleX, mousey * mouseScaleY))
            {
                homeScreenButtons[i].action();
                break; //in this program buttons will not overlap, so only one can be clicked at a time
            }
        }
        for (unsigned int i = 0; (programState > Settings) && i < editScreenButtons.size(); i++)
        {
            if (editScreenButtons[i].purpose == Clickable && editScreenButtons[i].over(mousex * mouseScaleX, mousey * mouseScaleY))
            {
                editScreenButtons[i].action();
                break;
            }
        }
    }
    else
        mousePressed = false;
    glutPostRedisplay();
}

void keyboardCB(unsigned char key, int mousex, int mousey) //window relative coordinates
{
    if (programState > Settings)
    {
        if (key == 27) //if escape is pressed, act like cancel
        {
            discardInput();
        }
        else if (key == 8 || key == 127) //if backspace or delete are pressed, remove the last character from the string
        {
            if (!(textBoxIndex == STRING_MAX - 1 && inputString[textBoxIndex] != '\0'))
                textBoxIndex -= 1;
            
            if (textBoxIndex < 0)
                textBoxIndex = 0;
              
            inputString[textBoxIndex] = '\0';
        }
        else if (key == 13) //if enter is pressed, act like "save"
        {
            saveInput();
        }
        else //add key to the input string when input is a normal character
        {
            inputString[textBoxIndex] = key;
            ++textBoxIndex;
        }
    }

    if (textBoxIndex >= STRING_MAX) //ensures the string is always null terminated and never overflowed
        textBoxIndex = STRING_MAX - 1;

    glutPostRedisplay();
}

void timeCB(int value)
{
    glutPostRedisplay();
    glutTimerFunc(1000, timeCB, 0);
}

void motionCB(int posx, int posy)
{
    mousePositionX = posx;
    mousePositionY = posy;
    glutPostRedisplay();
}

void drawButton(float startx, float starty, float endx, float endy, Color &color)
{
    glPushMatrix();
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glColor3f(color.r, color.g, color.b);
    glTranslatef(-1,1,0);
    glScalef(2.0f/(WINDOW_WIDTH), -2.0f/(WINDOW_HEIGHT), 1.0f);
    glBegin(GL_POLYGON);
		glVertex2f(startx,starty);
		glVertex2f(endx,starty);
        glVertex2f(endx,endy);
        glVertex2f(startx,endy);
	glEnd();
    glPopMatrix();
}

void drawButton(Button &button)
{
    glPushMatrix();
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    //change button color when hovered over or clicked on
    if (button.over(mousePositionX * mouseScaleX, mousePositionY * mouseScaleY) && (button.purpose == Hoverable || button.purpose == Clickable))
    {
        if (button.purpose == Clickable && mousePressed) //if button is clicked
            game[setNumber - 1].useClickColor(*(button.color));
        else //if button is hovered
            game[setNumber - 1].useHoverColor(*(button.color));
    }
    else //use regular button color when not clicked or hovered
        glColor3f(button.color->r, button.color->g, button.color->b);
    
    glTranslatef(-1,1,0);
    glScalef(2.0f/(WINDOW_WIDTH), -2.0f/(WINDOW_HEIGHT), 1.0f);
    glBegin(GL_POLYGON);
		glVertex2f(button.leftx,button.topy);
		glVertex2f(button.rightx,button.topy);
        glVertex2f(button.rightx,button.bottomy);
        glVertex2f(button.leftx,button.bottomy);
	glEnd();
    glPopMatrix();
}

void drawString(float posx, float posy, float size, char * str, FontStyle style)
{
    for (double i = 0; i <= style%3; i+=0.2)
    {
        for (double j = 0; j <= style%3; j+=0.2)
        {
            glPushMatrix();
            glMatrixMode(GL_PROJECTION);
            glLoadIdentity();
    
            glMatrixMode(GL_MODELVIEW);
            glLoadIdentity();
            glTranslatef((posx + i - WINDOW_WIDTH/2.0)/(WINDOW_WIDTH/2.0), (WINDOW_HEIGHT/2.0 - posy - j)/(WINDOW_HEIGHT/2.0), 0.0f);
            glScalef(size/70000.0f, size/31000.0f, 1.0f);
            if (style >= Italic && style < Underline)
                glMultMatrixf(shearMatrix);
            for (int i = 0; i < STRING_MAX && str[i] != '\0'; i++) 
            {
                glutStrokeCharacter(font, str[i]);
            }
            glPopMatrix();
        }
    }
}



void drawGrid()
{
    glPushMatrix();

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    glColor3f(0.95, 0.95, 0.3);
    glTranslatef(-1,1,0);
    glScalef(2.0f/(WINDOW_WIDTH), -2.0f/(WINDOW_HEIGHT), 1.0f);
    glBegin(GL_LINES);
        for (int i = 0; i <= columns; ++i)
        {
            glVertex2f(column[i],row[0]);
            glVertex2f(column[i],row[rows]);
        }
        for (int j = 0; j <= columns; ++j)
        {
            glVertex2f(column[0],row[j]);
            glVertex2f(column[columns],row[j]);
        }
		
	glEnd();
    glPopMatrix();
}



void reshapeCanvas(int w, int h)
{
    mouseScaleX = WINDOW_WIDTH * 1.0 / w;
    mouseScaleY = WINDOW_HEIGHT * 1.0 / h;

    glViewport(0, 0, w, h);
}

void init()
{
    initColumnsAndRows();
    createButtons();
    loadSet();
    gameBall = Sphere();
    initFont(font1, "Fonts/paper-mono-font/PaperMonoRegular-DY6r0.ttf", 50);
    //initFont(font2, "Fonts/hina-ming-chao/Hina-Mincho-Regular.ttf", 30);
}

void createButtons()
{
    homeScreenButtons.push_back(Button(column[2]+margin, row[3]+margin, column[8]-margin, row[5]-margin, &accentColor, Clickable, stateToEditTeam1));
    homeScreenButtons.push_back(Button(column[10]+margin, row[3]+margin, column[16]-margin, row[5]-margin, &accentColor, Clickable, stateToEditTeam2));
    
    //main score display panels
    homeScreenButtons.push_back(Button(column[2]+margin, row[5]+margin, column[5]-margin, row[13]-margin, &team1Color, DisplayOnly, nullptr));
    homeScreenButtons.push_back(Button(column[5]+margin, row[5]+margin, column[8]-margin, row[13]-margin, &team1Color, DisplayOnly, nullptr));
    homeScreenButtons.push_back(Button(column[10]+margin, row[5]+margin, column[13]-margin, row[13]-margin, &team2Color, DisplayOnly, nullptr));
    homeScreenButtons.push_back(Button(column[13]+margin, row[5]+margin, column[16]-margin, row[13]-margin, &team2Color, DisplayOnly, nullptr));

    //add and subtract from score buttons
    homeScreenButtons.push_back(Button(column[2]+margin, row[13]+margin, column[5]-margin, row[15]-margin, &accentColor, Clickable, decrementScore1));
    homeScreenButtons.push_back(Button(column[5]+margin, row[13]+margin, column[8]-margin, row[15]-margin, &accentColor, Clickable, incrementScore1));
    homeScreenButtons.push_back(Button(column[10]+margin, row[13]+margin, column[13]-margin, row[15]-margin, &accentColor, Clickable, decrementScore2));
    homeScreenButtons.push_back(Button(column[13]+margin, row[13]+margin, column[16]-margin, row[15]-margin, &accentColor, Clickable, incrementScore2));

    //set display and set option buttons
    homeScreenButtons.push_back(Button(column[8]+margin, row[5]+margin, column[10]-margin, row[9]-margin, &accentColor, Clickable, stateToEditSetNum));
    homeScreenButtons.push_back(Button(column[8]+margin, row[9]+margin, column[10]-margin, row[11]-margin, &accentColor, Clickable, saveSet));
    homeScreenButtons.push_back(Button(column[8]+margin, row[11]+margin, column[10]-margin, row[13]-margin, &accentColor, Clickable, discardSet));
    
    //timer time panel
    homeScreenButtons.push_back(Button(column[2]+margin, row[16]+margin, column[5]-margin, row[18]-margin, &accentColor, DisplayOnly, nullptr));
    homeScreenButtons.push_back(Button(column[5]+margin, row[16]+margin, column[13]-margin, row[18]-margin, &accentColor, DisplayOnly, nullptr));
    homeScreenButtons.push_back(Button(column[13]+margin, row[16]+margin, column[16]-margin, row[18]-margin, &accentColor, DisplayOnly, nullptr));

    //time panel
    homeScreenButtons.push_back(Button(column[5]+margin, row[0]+margin, column[13]-margin, row[2]-margin, &accentColor, DisplayOnly, nullptr));
    //settings panel
    homeScreenButtons.push_back(Button(column[17]-margin, row[0]+margin, column[18]-margin, row[2]-margin, &accentColor, DisplayOnly, nullptr));
    //fullscreen panel
    homeScreenButtons.push_back(Button(column[0]+margin, row[0]+margin, column[1]+margin, row[2]-margin, &accentColor, Clickable, fullScreenProgram));

    //set panels
    homeScreenButtons.push_back(Button(column[0]+margin/2, row[3]+margin/2, column[1], row[5]-margin/2, &accentColor, DisplayOnly, nullptr));
    homeScreenButtons.push_back(Button(column[0]+margin/2, row[5]+margin/2, column[1], row[6]-margin/2, &accentColor, DisplayOnly, nullptr));
    homeScreenButtons.push_back(Button(column[0]+margin/2, row[6]+margin/2, column[1], row[7]-margin/2, &accentColor, DisplayOnly, nullptr));
    homeScreenButtons.push_back(Button(column[0]+margin/2, row[7]+margin/2, column[1], row[8]-margin/2, &accentColor, DisplayOnly, nullptr));
    homeScreenButtons.push_back(Button(column[0]+margin/2, row[8]+margin/2, column[1], row[9]-margin/2, &accentColor, DisplayOnly, nullptr));
    homeScreenButtons.push_back(Button(column[0]+margin/2, row[9]+margin/2, column[1], row[10]-margin/2, &accentColor, DisplayOnly, nullptr));
    homeScreenButtons.push_back(Button(column[0]+margin/2, row[10]+margin/2, column[1], row[11]-margin/2, &accentColor, DisplayOnly, nullptr));
    homeScreenButtons.push_back(Button(column[0]+margin/2, row[11]+margin/2, column[1], row[12]-margin/2, &accentColor, DisplayOnly, nullptr));
    homeScreenButtons.push_back(Button(column[0]+margin/2, row[12]+margin/2, column[1], row[13]-margin/2, &accentColor, DisplayOnly, nullptr));
    homeScreenButtons.push_back(Button(column[0]+margin/2, row[13]+margin/2, column[1], row[14]-margin/2, &accentColor, DisplayOnly, nullptr));
    homeScreenButtons.push_back(Button(column[0]+margin/2, row[14]+margin/2, column[1], row[15]-margin/2, &accentColor, DisplayOnly, nullptr));

    //text editing buttons
    editScreenButtons.push_back(Button(70, 240, 350, 330, &accentColor, Clickable, discardInput));
    editScreenButtons.push_back(Button(450, 240, 730, 330, &accentColor, Clickable, saveInput));

}

void initColumnsAndRows()
{
    for (int i = 0; i <= columns; ++i)
    {
        column[i] = i*WINDOW_WIDTH/columns;
    }

    for (int i = 0; i <= rows; ++i)
    {
        row[i] = i*WINDOW_HEIGHT/rows;
    }
}



void stateToEditTeam1()
{
    programState = EditTeam1;
}
void stateToEditTeam2()
{
    programState = EditTeam2;
}
void stateToEditSetNum()
{
    programState = EditSetNum;
}
void stateToHomeScreen()
{
    programState = HomeScreen;
}



void saveInput()
{
    switch(programState)
    {
        case EditTeam1:
            game[setNumber - 1].setTeam1Name(inputString);
            break;
        case EditTeam2:
            game[setNumber - 1].setTeam2Name(inputString);
            break;
        case EditSetNum:
            toInt(inputString, setToLoad);
            loadSet();
            game[setNumber - 1].setSetNumber(setNumber);
            break;
        default:
            break;
    }
    discardInput(); //clean up input messes and set program state back to home
    stateToHomeScreen();
}

void discardInput()
{
    //clean up from any input
    for (int i = 0; i < STRING_MAX + 1; ++i)
    {
        inputString[i] = '\0';
    }
    textBoxIndex = 0;
    //go back to home state
    stateToHomeScreen();
}

void incrementScore1()
{
    game[setNumber - 1].incrementScore1();
}
void incrementScore2()
{
    game[setNumber - 1].incrementScore2();
}
void decrementScore1()
{
    game[setNumber - 1].decrementScore1();
}
void decrementScore2()
{
    game[setNumber - 1].decrementScore2();
}
void resetScore()
{
    game[setNumber - 1].resetScore();
}

void saveSet()
{
    //todo
    //put score1, score2, and timer time into an object in a list at index set - 1
    //maybe also store team colors and names

}

void loadSet()
{
    //if the set is already loaded, abort
    if (setToLoad == setNumber && game.size() >= setNumber)
        return;
    
    if (setToLoad <= 0)
        setToLoad = 1;

    //if the set to load does not exist, create a new set
    if (setToLoad > game.size() + 1) //if the set to load is higher than the game vector size, create a new set at the end of the list
    {
        game.push_back(Set());
        setToLoad = game.size();
    }
    else if (setToLoad == game.size() + 1 && game.size() > 0) //if the set to load is just after the end of the list, create a new set based on the current set at the end of the list
    {
        game.push_back(Set(game[setNumber - 1], setToLoad));
    }
    else if (setToLoad == game.size() + 1) //if there are no sets
    {
        game.push_back(Set());
    }

    //the set to load has been found or created, now load the data from it
    setNumber = game[setToLoad - 1].getSetNumber();
    if (setNumber != setToLoad) //if the loading number and object number are not the same, use the loading number
    {
        setNumber = setToLoad;
        game[setToLoad - 1].setSetNumber(setNumber);
    }
    
    accentColor = game[setToLoad - 1].getAccentColor();
    team1Color = game[setToLoad - 1].getTeam1Color();
    team2Color = game[setToLoad - 1].getTeam2Color();
}

void discardSet()
{
    //todo
    //check if current index (set number) is occupied and remove it
    resetScore();
} 

void fullScreenProgram()
{
    fullScreen = !fullScreen;
    if (fullScreen)
    {
        glutFullScreen();
    }
    else
    {
        glutReshapeWindow(WINDOW_WIDTH, WINDOW_HEIGHT); 
        glutPositionWindow(300, 100);
    }
}






