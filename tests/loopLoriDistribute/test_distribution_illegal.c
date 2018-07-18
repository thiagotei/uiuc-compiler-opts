static double a[100][100];
static double b[100][100];
int i0, i1;

extern int x;

void loop()
{
    #pragma uiuc_loridistribute 2
    for(i0 = 0; i0 < 100; i0 += 1) {
        for(i1 = 0; i1 < 100; i1 += 1) {
            
            a[i0][i1] = a[i0][i1 - 1];
            b[i0][i1] = a[i0][i1] * 10;

        }
    }
    
}
