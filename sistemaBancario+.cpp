#include <iostream>
#include <string>
#include <iomanip>
#include <mysql.h>  //biblioteca de la API de MySQL para la interaccion con la base de datos

using namespace std;

//una struct que agrupa y almacena temporalmente los datos de una fila de MySQL
struct Movimiento {
	string tipoMovimiento;
	double monto;
	double saldoFinal;
};

class ConexionBD {
private:
    MYSQL* conn;  //se crea un puntero (conn - conexion) el cual actua como un cable que apunta hacia el servido de MySQL
public:
    ConexionBD(){  //constructor de este objeto
        conn = mysql_init(NULL);  //aqui se designa un espacio en memoria para la conexion
        //aqui, el cable recibe distintos parametros para poder conectarse a la base de datos
        conn = mysql_real_connect(conn, "localhost", "root", "admin", "sistemabancario", 3306, NULL, 0);
    }
    MYSQL* tomarConexion() {  //metodo getter, el cual toma el cable anterior y se lo designa a otras clases que lo necesiten
        return conn;
    }
    void cerrarConexion() {  //con este metodo se libera memoria al desconectar el cable y cerrar la conexion con MySQL
        if (conn) {
            mysql_close(conn);
        }
    }
};

class CuentaBancaria{  //clase para las cuentas bancarias
	protected:  //protected para heredar los datos protegidos
		string numeroDeCuenta, nombreDelTitular, tipoDeCuenta, correoElectronico;
		double saldo;
	public:
		CuentaBancaria(string _numeroDeCuenta, string _nombreDelTitular, string _tipoDeCuenta, string _correoElectronico, double _saldo){
			numeroDeCuenta = _numeroDeCuenta;  //constructor de la clase, recibe los datos para la creacion de los objetos a crear
			nombreDelTitular = _nombreDelTitular;
			tipoDeCuenta = _tipoDeCuenta;
			correoElectronico = _correoElectronico;
			saldo = _saldo;
		}  //metodos que retornar datos para leer los mismos sin tener el permiso de protected
		string retornarNumeroDeCuenta(){
			return numeroDeCuenta;
		}
		double retornarSaldo(){  //metodos getter, retornan datos para su uso posterior
			return saldo;
		}
		string retornarNombreDelTitular(){
			return nombreDelTitular;
		}
		string retornarTipoDeCuenta(){
			return tipoDeCuenta;
		}
		void colocarNuevoSaldo(double nuevoSaldo){
			saldo = nuevoSaldo; //sobreescribe el saldo directo en la memoria RAM
		}
		void depositar(double monto){  //metodo para depositar
			if (monto > 0){    //si el monto es mayor a cero 
				saldo = saldo + monto;   //se suma el saldo directo en memoria

				actualizarSaldoEnBaseDeDatos();  //que llame a la funcion actualizar en base de datos para que se actualice
				registrarMovimientoEnBaseDeDatos("Deposito", monto, 0.0);  //guarda el deposito en la tabla de transacciones 

				cout<<"Deposito ralizado exitosamente"<<endl; 
				cout<<"Nuevo saldo : Q"<<saldo<<endl; 
			} else{
				cout<<"El saldo debe de ser mayor a 0..."<<endl; //sino muestra un mensaje al usuario  que el monto debe ser mayor a 0
			}
		}
		virtual void retirar(double monto){}  //metodo para retirar, para cada tipo de cuenta sera distinto
		void realizarTransferencia(string cuentaDestino, string correoDestino, double monto){  //metodo para realizar transferencias entre cuentas existentes
			if (monto > 0 && saldo >= monto) {  //validacion basica 
				CuentaBancaria receptor("", "", "", "", 0.0);  //crea un objeto temporal que representa a quien recibe la transferencia
		
					if (receptor.CargarDesdeBaseDeDatos(cuentaDestino)) {  //busca a la persona en la base de datos
						
						if (receptor.correoElectronico == correoDestino) {  //valida que el correo sea igual para evitar errores
							saldo = saldo - monto;  //a la cuenta origen se le resta el monto
							receptor.colocarNuevoSaldo(receptor.retornarSaldo() + monto);  //a la cuenta destino se le suma lo de la transferencia
				
							actualizarSaldoEnBaseDeDatos();  //se guardan los datos actualizados en ambas cuentas
							receptor.actualizarSaldoEnBaseDeDatos();
				
							registrarMovimientoEnBaseDeDatos("Transferencia Enviada", monto, 0.0);  //se guardan los movimientos en la base de datos
							receptor.registrarMovimientoEnBaseDeDatos("Transferencia Recibida", monto, 0.0);
				
							cout << "Transferencia realizada exitosamente a " << receptor.retornarNombreDelTitular() << "!" << endl;
							cout << "Nuevo saldo: Q" << saldo << endl;
						} else {
							cout << "Error: El correo electrï¿½nico no coincide con la cuenta destino." << endl;
						}
					} else {
						cout << "Error: La cuenta destino ingresada no existe." << endl;
					}
			} else {
				cout << "Fondos insuficientes o monto invalido." << endl;
			}
		}
		void mostrarHistorialDeTransferencias() {  //metodo que muestra el historial de transferencias de una cuenta
			ConexionBD baseDeDatos;  //se crea un objeto de la clase de conexion
			MYSQL* conn = baseDeDatos.tomarConexion();  //se usa el cable retornado anteriormente

			if (conn) {  //si la conexion es exitosa
				//se le pasa un query el cual unicamente trae los movimientos que tengan la palabra transferencia
				string query = "SELECT tipoMovimiento, monto, saldoFinal FROM transacciones WHERE numeroDeCuenta = '" + numeroDeCuenta + "' AND tipoMovimiento LIKE '%Transferencia%'";

				if (!mysql_query(conn, query.c_str())) {  //si se ejecuta correctamente
					MYSQL_RES* res = mysql_store_result(conn);  //se guarda el resultado en memoria
					
					if (res) {  //si la respuesta es positiva
						cout << "\n---------------------------------------------------" << endl;
						cout << "           HISTORIAL DE TRANSFERENCIAS             " << endl;
						cout << "---------------------------------------------------" << endl;
						cout << setw(28) << "MOVIMIENTO" << setw(15) << "MONTO" << "SALDO FINAL"<< endl;  //le da un espacio de 28 caracteres y 15 para que no salgan pegados los datos
						cout << "-------------------------------------------------------" << endl;  //se usa left ya que pega todo lo que se imprima a la derechd

						MYSQL_ROW row;  //se extraen fila por fila hasta que ya no haya ninguna restante
						while ((row = mysql_fetch_row(res))) {  
							string tipo = row[0] ? row[0] : "N/A";  //se crean variables que guardaran los datos de los movimientos
                        	string monto = row[1] ? row[1] : "0";
                        	string saldo = row[2] ? row[2] : "0";

                        	cout << left << setw(28) << tipo  //con setw se colocan las variables en el espacio que hemos designado anteriormente
                            	 << "Q" << setw(14) << monto
                            	 << "Q" << saldo << endl;
						}
						mysql_free_result(res);  //libera memoria de la tabla temporal
					}
				} else {
					cout << "Error en la consulta: " << mysql_error(conn) << endl;
				}
				baseDeDatos.cerrarConexion();
			} else {
				cout << "No se pudo conectar a la Base de Datos." << endl;
			}
		}
		void mostrarUltimos5Movimientos() {  //metodo que muestra los ultimos 5 movimientos generales de la cuenta ordenando del id mayor(mas recientes) a menor(mas antiguos)
			ConexionBD baseDeDatos;  //mismo proceso
			MYSQL* conn = baseDeDatos.tomarConexion();

			if (conn) {  //se le pasa el query
				string query = "SELECT tipoMovimiento, monto, saldoFinal FROM transacciones WHERE numeroDeCuenta = '" + numeroDeCuenta + "' ORDER BY idTransaccion DESC LIMIT 5";
  				//este metodo es muy similar al anterior
				if (!mysql_query(conn, query.c_str())) {
					MYSQL_RES* res = mysql_store_result(conn);
					
					if (res) {
						cout << "\n---------------------------------------------------" << endl;
						cout << "              ULTIMOS 5 MOVIMIENTOS                " << endl;
						cout << "---------------------------------------------------" << endl;
						cout << left << setw(28) << "MOVIMIENTO" << setw(15) << "MONTO" << "SALDO FINAL" << endl;
                    	cout << "---------------------------------------------------------------" << endl;
	
                    	MYSQL_ROW row;  //row = fila, funciona como un array que almacena de manera temporal una sola linea horizontal de la tabla en MySQL
                    	while ((row = mysql_fetch_row(res))) {  //este ciclo se repetira mientras haya movimientos, 
                        	string tipo = row[0] ? row[0] : "N/A";  //aqui, se guardan los datos de las transacciones, el ? sirve cuando si esta vacio algun dato, evita que se detenga el programa
                        	string monto = row[1] ? row[1] : "0";  //row[] guarda los datos de la fila correspondiente
                        	string saldo = row[2] ? row[2] : "0";  //evalua cada columna para verificar que tenga texto, si es asi, lo guarda en la variable, si no, le asigna N/A o 0 si no hay nada en monto y saldo

                        	cout << left << setw(28) << tipo
                            	 << "Q" << setw(14) << monto
                            	 << "Q" << saldo << endl;
						}
						mysql_free_result(res);
					}
				} else {
					cout << "Error en la consulta: " << mysql_error(conn) << endl;
				}
				baseDeDatos.cerrarConexion();
			} else {
				cout << "No se pudo conectar a la Base de Datos." << endl;
			}
		}
		void guardarEnBaseDeDatos(){  //metodo para guardar cuentas en la base de datos
			ConexionBD baseDeDatos;  //se crea un objeto de la clase de conexion
			MYSQL* conn = baseDeDatos.tomarConexion();  //con un puntero que llamamos conn, se conecta al metodo para iniciar la conexion con la base
			if(conn){  //si se conecta, a traves de una consulta se concatenan los datos el texto fijo de SQL, esto para que se agreguen en nuestro schema y en table
				string query = "INSERT INTO cuentas (numeroDeCuenta, nombreDelTitular, tipoDeCuenta, saldo, correoElectronico) VALUES('"
								+ numeroDeCuenta + "', '" + nombreDelTitular + "', '"
								+ tipoDeCuenta + "', " + to_string(saldo) + ", '" + correoElectronico + "')";  //se usa 'to_string' para volver el saldo de decimal a cadena de caracteres
				
				if(!mysql_query(conn, query.c_str())){  //se ejecuta, pide el puntero y que todos los datos sean string
					cout<<"¿Cuenta de "<<nombreDelTitular<<" guardada exitosamente en la Base de Datos!"<<endl;  //si no hubo error, la cuenta se registra en la columna correcta
				} else{
					cout<<"Error al guardar: "<<mysql_error(conn)<<endl;  //si hubo algun tipo de error
				}
				baseDeDatos.cerrarConexion();  //se cierra la conexion con la base
			} else{
				cout<<"No se pudo conectar a la Base de Datos"<<endl;  //si la primer condicion no se cumple
			}
		}
		void actualizarSaldoEnBaseDeDatos(){ // actualiza el saldo en la base de datos
			ConexionBD baseDeDatos; // objeto para conectar a la base
			MYSQL* conn = baseDeDatos.tomarConexion(); // se obtiene la conexion

    		if(conn){ // si hay conexion, se ejecuta el query
				string query = "UPDATE cuentas SET saldo = " + to_string(saldo) +
                		       " WHERE numeroDeCuenta = '" + numeroDeCuenta + "'";

        		if(!mysql_query(conn, query.c_str())){ // ejecuta el update
            		cout<<"Saldo actualizado correctamente."<<endl;
        		} else{
            		cout<<"Error al actualizar saldo: "<<mysql_error(conn)<<endl;
        		}
				baseDeDatos.cerrarConexion(); // cierra la conexion
		    } else{
        		cout << "No se pudo conectar a la base de datos." << endl;
    		}
		}
		void registrarMovimientoEnBaseDeDatos(string tipoMovimiento, double monto, double comision){ // guarda el movimiento
			ConexionBD baseDeDatos; // objeto para conectar a la base
			MYSQL* conn = baseDeDatos.tomarConexion(); // se obtiene la conexion

    		if(conn){ // si hay conexion, se ejecuta el query
        			string query = "INSERT INTO transacciones "
                    			   "(numeroDeCuenta, tipoMovimiento, monto, comision, saldoFinal) VALUES ('"
                    			   + numeroDeCuenta + "', '"
                    			   + tipoMovimiento + "', "
                    			   + to_string(monto) + ", "
                    			   + to_string(comision) + ", "
  								   + to_string(saldo) + ")";

       			if(!mysql_query(conn, query.c_str())){ // ejecuta el insert
            		cout<<"Movimiento registrado correctamente."<<endl;
        		} else{
            		cout<<"Error al registrar movimiento: "<<mysql_error(conn)<<endl;
        		}
				baseDeDatos.cerrarConexion(); // cierra la conexion
			} else{
        		cout << "No se pudo conectar a la base de datos." << endl;
    		}
		}
		bool CargarDesdeBaseDeDatos(string numCuentaBuscada){  //metodo que busca la cuenta en la base por medio de un numero que estemos buscando
			ConexionBD baseDeDatos;  //de igual manera, se crea un objeto, se le asigna unpuntero para el metodo de iniciar la conexion
			MYSQL* conn = baseDeDatos.tomarConexion();
			
			if(conn){
				string query = "SELECT * FROM cuentas WHERE numeroDeCuenta = '" + numCuentaBuscada + "'";  //a traves de una consulta, se busca la fila en la cual el numero de cuenta buscado coincida con el numero de cuenta que exista dentro
				
				if(!mysql_query(conn, query.c_str())){  //se ejecuta la consulta
					MYSQL_RES* res = mysql_store_result(conn);
					
					if(res){
						MYSQL_ROW row = mysql_fetch_row(res);  //ya encontrada la informacion, esta instruccion crea un espacio especial en memoria RAM para mostrarla en el programa
						
						if(row){  //si se creo correctamente el espacio en memoria
							this->numeroDeCuenta = row[1];  //se sobreescriben las variables vacias de la clase cuentaBancaria con los datos de MYSQL
							this->nombreDelTitular = row[2];  //'this' quiere decir explicitamente "la variable de este objeto"
							this->tipoDeCuenta = row[3];  //se empieza con indice 1 ya que 0 puede ser un indice que autoicrementa en MYSQL y no nos sirve en la muestra en pantalla
							this->saldo = stod(row[4]);  //a traves de 'stod' se transforma el saldo, que es string en MYSQL a double 
							this->correoElectronico = row[5];
							mysql_free_result(res);  //con esto limpiamos memoria eliminando la table en el espacio que habiamos asignado
							baseDeDatos.cerrarConexion();  //se cierra la conexion
							return true;  //se retorna true para avisar que se ejecuto todo con exito
						}
						mysql_free_result(res);  //si el numero de cuenta no existe, se limpia la memoria de igual manera
					}
				} else{
					cout<<"Error en la consulta: "<<mysql_error(conn)<<endl;  //si ocurre algun error
				}
				baseDeDatos.cerrarConexion();  //se cierra la conexion
			}
		return false;  //si algo falla, avisa que no se completo el metodo
		}
};

class CuentaAhorro : public CuentaBancaria{  //clase hija que hereda lo publico y protected de la clase padre
	public:
		CuentaAhorro(string _numeroDeCuenta, string _nombreDelTitular, string _correoElectronico, double _saldo)
		: CuentaBancaria(_numeroDeCuenta, _nombreDelTitular, "Ahorro", _correoElectronico, _saldo){
		}
		void retirar(double monto) override{
			double comision = monto * 0.02;  //calcula la comision del 2%
			double montoTotal = monto + comision;  //despues calcula cuanto de va a descontar del mointo

			if (monto > 0 && saldo >= montoTotal){  //valida que el monto sea mayor a cero  y  que saldo sea mayor o igual a monto(que el saldo alcance para el retiro de la comision)
				saldo = saldo - montoTotal; //descuenta dinero
				actualizarSaldoEnBaseDeDatos(); //llama a la funcion actualizar saldo en base de datos
				registrarMovimientoEnBaseDeDatos("Retiro Ahorro", monto, comision); // Guarda el retiro en la tabla transacciones 
	
				cout<<"Retiro realizado exitosamente"<<endl;
				cout<<"Monto retirado: Q"<< monto<<endl;
				cout<<"Comision 2%: Q"<< comision<<endl;
				cout<<"Nuevo saldo: Q"<< saldo<<endl;

			} else{
				cout<<"Fondos insuficientes o monto invalido"<<endl; 
			}
		}
};

class CuentaMonetaria : public CuentaBancaria{  //otra clase hija
	public:
		CuentaMonetaria(string _numeroDeCuenta, string _nombreDelTitular, string _correoElectronico, double _saldo)
		: CuentaBancaria(_numeroDeCuenta, _nombreDelTitular, "Monetaria", _correoElectronico, _saldo){
		}
		void retirar(double monto) override{ 
			if (monto > 0 && saldo >= monto){  //valida que el monto sea mayor a cero  y  que saldo sea mayor o igual a monto(que el saldo alcance para el retiro de la comision)
				saldo = saldo - monto; //descuenta dinero
				actualizarSaldoEnBaseDeDatos(); //llama a la funcion actualizar saldo en base de datos 
				registrarMovimientoEnBaseDeDatos("Retiro Monetaria", monto, 0.0); // Guarda el retiro en la tabla transaccione

				cout<<"Retiro realizado exitosamente"<<endl;
				cout<<"Monto retirado: Q"<< monto<<endl;
				cout<<"Sin comision :"<<endl;
				cout<<"Nuevo saldo: Q"<<saldo<<endl;
			} else{
				cout<<"fondos insuficientes o monto invalido"<<endl; 
			}
		}
};

class SistemaBancario {  //clase que controla todo
	private:
    	CuentaBancaria* cuentaActual;  //puntero que permite guardar memoria para la persona que ha iniciado sesion
	public:
    	SistemaBancario() {  //con este contructor se inicia vacio por seguridad
        	cuentaActual = nullptr; // Al empezar, no hay ninguna sesion activa
    	}
    	~SistemaBancario() {  //destructor, el cual limpia la memoria al cerrar el programa
    	    cerrarSesion();
    	}
    	void iniciar() {  //metodo principal de la clase
    	    int opcion;
    	    do {  //ciclo que se repite indefinidad veces
    	    	system("cls");  //limpia pantalla
        	    mostrarMenuPrincipal();  //llama al metodo que muestra el menu de opciones
            	cout << "Seleccione una opcion: ";
            	cin >> opcion;
            	cin.ignore(); // Limpia el salto de linea del buffer

            	switch (opcion) {  //se llaman a los metodos debidos dependiendo de la opcion elegida
            	    case 1:
            	        iniciarSesion();  
            	        system("pause");  //para que el usuario pueda visualizar de manera correcta
            	        break;
            	    case 2:
            	        registrarNuevaCuenta();
            	        system("pause");
            	        break;
            	    case 3:
            	        cout << "\nGracias por utilizar el sistema bancario. Â¡Hasta pronto!" << endl;
            	        break;
            	    default:
            	        cout << "Opcion invalida. Intente de nuevo." << endl;
            	        system("pause");
            	}
        	} while (opcion != 3);
    	}
		void mostrarMenuPrincipal() {  //muestra las opciones a elegir
        	cout << "\n===================================================" << endl;
        	cout << "                SISTEMA BANCARIO                   " << endl;
        	cout << "===================================================" << endl;
        	cout << "1. Iniciar Sesion" << endl;
        	cout << "2. Registrar Nueva Cuenta" << endl;
        	cout << "3. Salir" << endl;
        	cout << "---------------------------------------------------" << endl;
    	}
		void mostrarMenuCuenta() {  //al haber elegido la primer opcion
        	int opcion;
        	do {
        		system("cls");
            	cout << "\n===================================================" << endl;
            	cout << "    BIENVENIDO(A): " << cuentaActual->retornarNombreDelTitular() << endl;  //gracias a los metodos getters podremos visualizar esos datos en pantalla
            	cout << "    No. Cuenta: " << cuentaActual->retornarNumeroDeCuenta() << endl;
            	cout << "    Tipo de Cuenta: " << cuentaActual->retornarTipoDeCuenta() << endl;
            	cout << "    Saldo Actual: Q" << cuentaActual->retornarSaldo() << endl;
            	cout << "===================================================" << endl;
            	cout << "1. Depositar" << endl;  //opciones para cada cuenta
            	cout << "2. Retirar" << endl;
            	cout << "3. Realizar Transferencia" << endl;
            	cout << "4. Ver Historial de Movimientos" << endl;
            	cout << "5. Ver Historial de Transferencias" << endl;
            	cout << "6. Ver Ultimos 5 Movimientos" << endl;
            	cout << "7. Cerrar Sesion" << endl;
            	cout << "---------------------------------------------------" << endl;
            	cout << "Seleccione una opcion: ";
            	cin >> opcion;
            	cin.ignore();

    	        switch (opcion) {  //segun cada opcion, llama al metodo correcto
        	        case 1: 
						procesarDeposito(); 
						system("pause");
						break;
                	case 2:
						procesarRetiro();
						system("pause"); 
						break;
                	case 3: 
						procesarTransferencia(); 
						system("pause");
						break;
                	case 4: 
						mostrarHistorialDeMovimientos(); 
						system("pause");
						break; // Metodo de Daniel
                	case 5: 
						cuentaActual->mostrarHistorialDeTransferencias(); 
						system("pause");
						break; // Metodo de Daniel
                	case 6: 
						cuentaActual->mostrarUltimos5Movimientos(); 
						system("pause");
						break; // Metodo de Daniel
                	case 7: 
						cerrarSesion(); 
						system("pause");
						break;
                	default: 
						cout << "Opcion invalida." << endl;
						system("pause");
            	}
        	} while (cuentaActual != nullptr); // Si se cierra la sesion, sale al menu principal
    	}
		void registrarNuevaCuenta() {  //si se elige la segunda opcion
        	system("cls");  //limpia pantalla
			string num, nombre, correo;  //se declaran las variables para que se cree un nuevo objeto de la clase cuentabancaria
        	double saldoInicial;
        	int tipoInt;

        	cout << "\n--- REGISTRO DE NUEVA CUENTA ---" << endl;
        	cout << "Ingrese Numero de Cuenta: "; cin >> num;
        	cin.ignore();
        	cout << "Ingrese Nombre del Titular: "; 
			getline(cin, nombre);
        	cout << "Ingrese Correo Electronico: "; 
			cin >> correo;
        	cout << "Seleccione Tipo de Cuenta (1. Ahorro / 2. Monetaria): "; 
			cin >> tipoInt;
        	cout << "Ingrese Saldo Inicial: Q"; 
			cin >> saldoInicial;

        	CuentaBancaria* nuevaCuenta = nullptr;  

        	if (tipoInt == 1) {  //dependiendo de la opcion elegida para el tipo de cuenta
        	    nuevaCuenta = new CuentaAhorro(num, nombre, correo, saldoInicial);  //se usa new para la creacion de un nuevo objeto y que se le reserve memoria
        	} else if (tipoInt == 2) {
            	nuevaCuenta = new CuentaMonetaria(num, nombre, correo, saldoInicial);
        	} else {
        		cout << "Tipo de cuenta invalido. Registro cancelado." << endl;
            	return;
        	}
        	nuevaCuenta->guardarEnBaseDeDatos();  //la cuenta recien creada se guarda en la base
        	delete nuevaCuenta; // Liberamos memoria temporal
    	}
		void iniciarSesion() {
			system("cls");
        	string numBuscado;
        	cout << "\n--- INICIO DE SESION ---" << endl;  //para poder iniciar sesion, se pide el numero de cuenta
        	cout << "Ingrese su Numero de Cuenta: ";
        	cin >> numBuscado;

        	// Primero usamos un objeto generico para verificar si existe en la BD
        	CuentaBancaria cuentaTemp("", "", "", "", 0.0);
        
        	if (cuentaTemp.CargarDesdeBaseDeDatos(numBuscado)) {
            	// Conexion auxiliar rapida para verificar el TIPO de cuenta en la BD
            	// y asi­ instanciar la clase hija correcta (Ahorro o Monetaria)
            	ConexionBD baseDeDatos;
            	MYSQL* conn = baseDeDatos.tomarConexion();
            	string tipoCuentaBD = "Monetaria"; // Por defecto

            	if (conn) {
                	string query = "SELECT tipoDeCuenta FROM cuentas WHERE numeroDeCuenta = '" + numBuscado + "'";
                	
					if (!mysql_query(conn, query.c_str())) {
                    	MYSQL_RES* res = mysql_store_result(conn);
                    	
						if (res) {
                        	MYSQL_ROW row = mysql_fetch_row(res);
                       
					    	if (row && row[0]) tipoCuentaBD = row[0];  //se captura el tipo de cuenta
                        	mysql_free_result(res);
                    	}
                	}
                	baseDeDatos.cerrarConexion();
            	}

            	// Asignamos dynamic memory a cuentaActual segun corresponda para que los 'override' funcionen
            	if (tipoCuentaBD == "Ahorro") {
            	    cuentaActual = new CuentaAhorro("", "", "", 0.0);
            	} else {
                	cuentaActual = new CuentaMonetaria("", "", "", 0.0);
            	}

            	// Cargamos los datos reales en nuestro puntero polimorfico
            	cuentaActual->CargarDesdeBaseDeDatos(numBuscado);
            	cout << "\n¡Sesion iniciada exitosamente!" << endl;
            	mostrarMenuCuenta();
        	} else {
            	cout << "Error: El numero de cuenta no existe." << endl;
        	}
    	}
    	void cerrarSesion() {
        	if (cuentaActual != nullptr) {
            	delete cuentaActual; // Borra la cuenta de memoria
            	cuentaActual = nullptr;
            	cout << "Sesion cerrada correctamente." << endl;
        	}
    	}
    	void procesarDeposito() {
        	if (cuentaActual) {
            	double monto;
            	cout << "Ingrese el monto a depositar: Q";
            	cin >> monto;
            	cuentaActual->depositar(monto);
        	}
    	}
    	void procesarRetiro() {
        	if (cuentaActual) {
            	double monto;
            	cout << "Ingrese el monto a retirar: Q";
            	cin >> monto;
            	cuentaActual->retirar(monto); // Llama al 'retirar' (Ahorro o Monetaria)
        	}
    	}
    	void procesarTransferencia() {
        	if (cuentaActual) {
            	string cuentaDestino, correoDestino;
            	double monto;
            	cout << "Ingrese la cuenta destino: "; cin >> cuentaDestino;
            	cout << "Ingrese el correo de la cuenta destino: "; cin >> correoDestino;
            	cout << "Ingrese el monto a transferir: Q"; cin >> monto;
            
            	cuentaActual->realizarTransferencia(cuentaDestino, correoDestino, monto);
        	}
    	}
		void mostrarHistorialDeMovimientos(){ //este metodo es muy parecido a los anteriores
			if (cuentaActual) {  //se necesita una cuenta existente
				ConexionBD baseDeDatos;
				MYSQL* conn = baseDeDatos.tomarConexion();

				if (conn) {
					string query = "SELECT tipoMovimiento, monto, saldoFinal FROM transacciones WHERE numeroDeCuenta = '" + cuentaActual->retornarNumeroDeCuenta() + "'";
					
					if (!mysql_query(conn, query.c_str())) {
						MYSQL_RES* res = mysql_store_result(conn);
						
						if (res) {
							cout << "\n---------------------------------------------------" << endl;
							cout << "             HISTORIAL DE MOVIMIENTOS              " << endl;
							cout << "---------------------------------------------------" << endl;
							
							cout<<left<<setw(28)<<"MOVIMIENTO"<<setw(15)<<"MONTO"<<"SALDO FINAL"<<endl;
							cout<<"-----------------------------------------------------"<<endl;
							
							MYSQL_ROW row;
							while ((row = mysql_fetch_row(res))) {  //funciona de igual manera que las anteriores
								Movimiento mov;
								mov.tipoMovimiento = row[0] ? row[0] : "N/A";
								mov.monto = row[1] ? stod(row[1]) : 0.0;
								mov.saldoFinal = row[2] ? stod(row[2]) : 0.0;
						
								cout << left << setw(28) << mov.tipoMovimiento
							    	 << "Q" << setw(14) << mov.monto 
						    		 << "Q" << mov.saldoFinal << endl;
							}
							mysql_free_result(res);
						}
					} else {
						cout << "Error en la consulta: " << mysql_error(conn) << endl;
					}
					baseDeDatos.cerrarConexion();
				} else {
					cout << "No se pudo conectar a la Base de Datos." << endl;
				}
			} else {
				cout << "Debe iniciar sesion primero para ver el historial." << endl;
			}
		}
}; 

int main() {
    // Alfredo - Creacion de objeto y llamada al metodo iniciar
    SistemaBancario sistema;
    sistema.iniciar();
    
    return 0;
}
