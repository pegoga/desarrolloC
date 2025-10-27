#include <windows.h>
#include <stdio.h>
#include <string.h>

#define TIMER_ID 1
#define TEXT_SPEED 1
#define COLOR_TIMER_ID 2
#define COLOR_CHANGE_INTERVAL_MS 5000

char texto[1024] = "Cargando mensaje..."; //texto a mostrar
int xPos = 400; //posicion horizontal donde inica el texto
SIZE textSize; //Una estructura para guardar el tamaño del texto (textSize), útil para saber cuándo el texto sale de la pantalla.




static COLORREF colores[] = {
    RGB(255,0,0),    // Rojo
    RGB(0,255,0),    // Verde
    RGB(0,0,255),    // Azul
    //RGB(255,255,0),  // Amarillo
    RGB(255,0,255),  // Magenta
    RGB(0,255,255),  // Cian
    RGB(255,165,0),  // Naranja
    //RGB(128,128,128),// Gris
    //RGB(255,255,255),// Blanco
    RGB(0,0,0),      // Negro
    RGB(255,192,203) // Rosa
};
static int colorIndex = 0; //un índice (colorIndex) que se actualiza periódicamente para cambiar el color del texto.




/*
Función de procesamiento de mensajes WindowProc
Esta función responde a eventos de la ventana:
WM_PAINT
WM_TIMER
WM_DESTROY
*/
LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam); 




/*
Función para leer el archivo
Abre el archivo mensaje.txt.
Lee línea por línea y concatena el contenido en texto.
Reemplaza saltos de línea por espacios.
Elimina espacios al final.
Calcula el ancho del texto usando GetTextExtentPoint32.
*/
void LeerTextoDesdeArchivo(const char* nombreArchivo) {
    FILE* archivo = fopen(nombreArchivo, "r");
    if (archivo != NULL) {
        texto[0] = '\0';
        char buffer[256];
        while (fgets(buffer, sizeof(buffer), archivo)) {
            size_t len = strlen(texto);
            if (len < sizeof(texto) - 1) {
                strncat(texto, buffer, sizeof(texto) - len - 1);
            }
        }
        fclose(archivo);
        // Replace newlines with spaces
        for (char* p = texto; *p; ++p) {
            if (*p == '\n') *p = ' ';
        }
        // Trim trailing space
        size_t len = strlen(texto);
        while (len > 0 && texto[len-1] == ' ') {
            texto[--len] = '\0';
        }
        // Calculate text width
        HDC hdc = GetDC(NULL);
        GetTextExtentPoint32(hdc, texto, len, &textSize);
        ReleaseDC(NULL, hdc);
    } else {
        strcpy(texto, "⚠️ No se pudo leer el archivo.");
        HDC hdc = GetDC(NULL);
        GetTextExtentPoint32(hdc, texto, strlen(texto), &textSize);
        ReleaseDC(NULL, hdc);
    }
}




/*
Función WINAPI WinMain
Registra una clase de ventana (RegisterClass).
Llama a LeerTextoDesdeArchivo.
Crea la ventana (CreateWindowEx) con tamaño y estilo definidos.
Muestra la ventana (ShowWindow, UpdateWindow).
Inicia dos temporizadores:
    Uno para mover el texto.
    Otro para cambiar el color.
Entra en el bucle de mensajes (GetMessage, DispatchMessage).
*/
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    const char CLASS_NAME[] = "TickerClase";

    WNDCLASS wc = { };
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW+1);

    if (!RegisterClass(&wc)) {
        MessageBox(NULL, "Failed to register class", "Error", MB_OK);
        return 0;
    }

    LeerTextoDesdeArchivo("mensaje.txt");

    HWND hwnd = CreateWindowEx(
        0,
        CLASS_NAME,
        "Informativo",
        WS_OVERLAPPEDWINDOW ^ WS_THICKFRAME ^ WS_MAXIMIZEBOX,
        //default debajo
        //CW_USEDEFAULT, CW_USEDEFAULT, 400, 50, //tam
        680, 5, 400, 50, //tam
        NULL,
        NULL,
        hInstance,
        NULL
    );

    if (hwnd == NULL) return 0;

    ShowWindow(hwnd, nCmdShow);
    SetLayeredWindowAttributes(hwnd, RGB(255,255,255), 0, LWA_COLORKEY);  //transparente
    UpdateWindow(hwnd);

    SetTimer(hwnd, TIMER_ID, 30, NULL);
    SetTimer(hwnd, COLOR_TIMER_ID, COLOR_CHANGE_INTERVAL_MS, NULL);

    MSG msg = { };
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return 0;
}




/*
Esta función responde a eventos de la ventana:
WM_PAINT
    Se dibuja el texto en pantalla con el color actual.
    Se usa TextOut para mostrar el texto en la posición xPos.
WM_TIMER
    Si el temporizador es TIMER_ID, se mueve el texto hacia la izquierda.
    Si el texto sale de la ventana, se reinicia desde la derecha.
    Si el temporizador es COLOR_TIMER_ID, se cambia el color del texto.
WM_DESTROY
    Se detienen los temporizadores y se cierra la aplicación.
*/
LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    PAINTSTRUCT ps;
    HDC hdc;
    RECT rect;

    
    switch (uMsg) {
        case WM_PAINT:
            hdc = BeginPaint(hwnd, &ps);
            GetClientRect(hwnd, &rect);
            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, colores[colorIndex]);
            TextOut(hdc, xPos, 1, texto, strlen(texto));  //pos
            EndPaint(hwnd, &ps);
            break;

        
    case WM_TIMER:
        if (wParam == TIMER_ID) {
            xPos -= TEXT_SPEED;
            GetClientRect(hwnd, &rect);
            if (xPos < -textSize.cx) {
                xPos = rect.right;
            }
            InvalidateRect(hwnd, NULL, TRUE);
        } else if (wParam == COLOR_TIMER_ID) {
            colorIndex = (colorIndex + 1) % (sizeof(colores)/sizeof(colores[0]));
        }
        break;


        case WM_DESTROY:
            KillTimer(hwnd, TIMER_ID);
            PostQuitMessage(0);
            return 0;
    }

    return DefWindowProc(hwnd, uMsg, wParam, lParam); //Si el mensaje no es uno de los anteriores, se pasa al procedimiento por defecto de Windows.
}
