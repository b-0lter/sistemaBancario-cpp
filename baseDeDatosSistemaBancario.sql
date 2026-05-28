CREATE DATABASE sistemaBancario;  -- crea la base de datos en la cual se guardaran todas las tablas
USE sistemaBancario;  -- indica que todo lo que se realice dentro de la base ya creada

CREATE TABLE cuentas(  -- se crea una tabla que contendra todos los datos
	idCuenta INT AUTO_INCREMENT PRIMARY KEY,  -- esta llave primaria le asigna un numero a cada cuenta para su identificacion, es un numero que crece conforme se agregan cuentas
    numeroDeCuenta VARCHAR(20) UNIQUE NOT NULL,  -- con UNIQUE se asegura que no existan 2 cuentas con el mismo No. de cuenta, ademas que no debe estar vacio este apartado
    nombreDelTitular VARCHAR(100) NOT NULL,  -- aqui se almacena el nombre del titular, el cual puede tener hasta 100 letras
    tipoDeCuenta ENUM("Monetaria", "Ahorro") NOT NULL,  -- con ENUM nos aseguramos que no se confundan palabras para los tipos de cuentas, los cuales solo son 2
    saldo DECIMAL(15, 2) DEFAULT 0.00,  -- con DECIMAL permite ingresar numeros muy grandes con 2 decimales, y con DEFAULT, si no se ingresa un saldo, inicia en 0
    correoElectronico VARCHAR(100)  -- almacena el correo electronico, al no tener NOT NULL, es un dato opcional
);

DROP TABLE IF EXISTS transacciones;
CREATE TABLE transacciones(  -- siguiente tabla, la cual sera la de las transacciones o movimientos de la cuenta
	idTransaccion INT AUTO_INCREMENT PRIMARY KEY,  -- de igual manera, se le asigna una llave primaria, la cual incrementa en cada transaccion
    numeroDeCuenta VARCHAR(20) NOT NULL,  -- esta fila debera ser exactamente igual a la columna de la tabla cuentas para su ejecucion
    tipoMovimiento VARCHAR(50) NOT NULL,  -- aqui se guardan los textos que indican que transaccion se realizo, no deben ser vacios
    monto DECIMAL(15, 2) NOT NULL,  -- aqui se guarda la cantidad de dinero que se movio, ingreso, etc.
    comision DECIMAL(15, 2) DEFAULT 0.00,  -- ya que la cuenta ahorro cobra comision, se la coloca a esas cuentas, si no, pone 0 en comision
    saldoFinal DECIMAL(15, 2) NOT NULL,  -- aqui se guarda cuanto dinero queda despues de cada transaccion
    fecha TIMESTAMP DEFAULT CURRENT_TIMESTAMP,  -- aqui se guarda la hora y fecha en que se realiza la transaccion, tecnicamente, TIMESTAMP captura el reloj de la computadora en el momento exacto en que se hacen las transacciones
    FOREIGN KEY (numeroDeCuenta) REFERENCES cuentas(numeroDeCuenta)  
    -- la llave foranea, la cual se ancla directamente con la cuenta en cuestion, por eso se usa REFERENCES, ademas que evita que se borren las cuentas si tienen transacciones
);

SELECT * FROM cuentas;  -- sirven para visualizar todos los datos de la tabla en cuestion
SELECT * FROM transacciones;