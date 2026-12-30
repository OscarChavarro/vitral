/**
Test program that shows how to run commands of the operating system from Java
and take their standard output.

NOTE: Commands that redirect their output to files do not do it here (the files
      are not created). To make them work, the redirections have to be inside
      scripts, and the scripts be run.

Oscar Chavarro, Fundacion Universidad San Martin, September 27, 2003.
This code is under the GNU/GPL license (http://www.gnu.org)
*/

import java.io.InputStream;
import java.io.IOException;

public class corredor {

    public Process lanzarProcesoDelSistemaOperacional(String comando) 
    {
        Process proceso;
        Runtime entornoDeEjecucion = Runtime.getRuntime();
        try {
            proceso = entornoDeEjecucion.exec(comando);
        }
        catch(Exception error){
            System.out.println(error);
            proceso = null;
        }
        return proceso;
    }

    public void imprimirSalidaEstandar(Process proceso) 
    {
        int i, n = 0;

        InputStream salida = proceso.getInputStream();
        byte arr[] = new byte[512];

        try {
            do {
                n = salida.read(arr);
                for ( i = 0; i < arr.length && i < n; i++ ) {
                    System.out.print((char)arr[i]);
                }
            } while ( n > 0 );
        }
        catch(IOException error) {
            System.out.println("ERROR intentando leer salida standard del comando!");
            System.out.println(error);
        }

    }

    public corredor() 
    {
        System.out.println("Programa de prueba para la ejecucion de comandos del sistema operacional.");
    }

    public static void main(String parametros[]) 
    {
        corredor a = new corredor();
        String comando = "ls -al /";

        Process proceso = a.lanzarProcesoDelSistemaOperacional(comando);

        System.out.println("- Contenido de la salida estandard del comandito ----------------------");
        a.imprimirSalidaEstandar(proceso);
        System.out.println("-----------------------------------------------------------------------");
    }
};
