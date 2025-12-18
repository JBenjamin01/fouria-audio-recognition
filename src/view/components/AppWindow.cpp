#include "AppWindow.h"
#include <QApplication>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFrame>
#include <QSpacerItem>
#include <QSizePolicy>
#include <QPushButton>
#include <QLineEdit>
#include <QTextEdit>
#include <QFileDialog>
#include <QFileInfo>
#include <QProgressBar>
#include <QLabel>
#include <QMessageBox>
#include <QStyle>
#include <QStackedLayout>
#include <QPixmap>
#include <QCoreApplication>
#include <QDir>
#include <QMediaPlayer>
#include <QAudioOutput>

#include "../../model/audio/LectorAudio.h"
#include "../../model/procesamiento/Espectrograma.h"
#include "../../model/procesamiento/DetectorPicos.h"
#include "../../model/procesamiento/GeneradorHashes.h"
#include "../../controller/services/ServicioProcesamientoFactory.h"
#include "../../controller/services/Resultado.h"
#include "../../controller/services/Tipos.h"

AppWindow::AppWindow(QWidget* parent) : QMainWindow(parent), baseDatos_(std::make_unique<BaseDatosHashes>()), mediaPlayer_(std::make_unique<QMediaPlayer>()), mediaStart_(std::make_unique<QMediaPlayer>()), mediaClick_(std::make_unique<QMediaPlayer>()), audioStart_(std::make_unique<QAudioOutput>()), audioClick_(std::make_unique<QAudioOutput>()) {
    aplicarTema();
    reproducirSonidoFondo();
    inicializarSonidosUI();

    paginaIntro_ = crearPantallaIntro();
    paginaMain_ = crearPaginaPrincipal();

    auto* central = new QWidget(this);
    stack_ = new QStackedLayout(central);
    stack_->addWidget(paginaIntro_);
    stack_->addWidget(paginaMain_);
    stack_->setCurrentWidget(paginaIntro_);
    setCentralWidget(central);

    setWindowTitle("Fouria — Sistema de Reconocimiento de Audio");

    observable_ = std::make_shared<ProgresoObservable>();
    observable_->suscribir([this](const std::string& etapa, double p) {
        QMetaObject::invokeMethod(this, [this, etapa, p]() {
            if (etapa == "lectura_audio") {
                actualizarProgreso(p);
            }
        }, Qt::QueuedConnection);
    });

    connect(btnCargar_, &QPushButton::clicked, this, [this]() {
        reproducirSonidoClick();
        onCargarDB();
    });
    connect(btnIndexar_, &QPushButton::clicked, this, [this]() {
        reproducirSonidoClick();
        onIndexarCanciones();
    });
    connect(btnSeleccionarQuery_, &QPushButton::clicked, this, [this]() {
        reproducirSonidoClick();
        onSeleccionarQuery();
    });
    connect(btnBuscar_, &QPushButton::clicked, this, [this]() {
        reproducirSonidoClick();
        onBuscar();
    });
    connect(btnComenzar_, &QPushButton::clicked, this, [this]() {
        reproducirSonidoStart();
        mostrarMain();
    });
}

void AppWindow::aplicarTema() {
    const QString styles = R"(
    QMainWindow { background: #050A14; }
    QLabel#HeroTitle { color: #EAF2FF; font-size: 28px; font-weight: 800; letter-spacing: 1.8px; }
    QLabel#HeroSubtitle { color: #9fb1cc; font-size: 14px; }
    QFrame#Card { background: #0b1424; border: 1px solid #112039; border-radius: 14px; }
    QLabel { color: #d9e6ff; }
    QLineEdit { background: #081020; color: #eaf2ff; border: 1px solid #1f3152; border-radius: 8px; padding: 8px; }
    QTextEdit { background: #081020; color: #d9e6ff; border: 1px solid #1f3152; border-radius: 10px; }
    QProgressBar { background: #081020; border: 1px solid #1f3152; border-radius: 8px; color: #eaf2ff; text-align: center; }
    QProgressBar::chunk { background: #47c0ff; border-radius: 6px; }
    QPushButton.Primary { background: qlineargradient(x1:0,y1:0,x2:1,y2:0, stop:0 #2d9dff, stop:1 #5ad6ff); color: #041024; border-radius: 10px; padding: 10px 16px; font-weight: 700; border: none; }
    QPushButton.Primary:hover { background: qlineargradient(x1:0,y1:0,x2:1,y2:0, stop:0 #3fb0ff, stop:1 #6ce3ff); }
    QPushButton.Secondary { background: transparent; color: #eaf2ff; border: 1px solid #47c0ff; border-radius: 10px; padding: 10px 16px; font-weight: 600; }
    QPushButton.Secondary:hover { background: #0f1c32; }
    QPushButton.OutlineGlow { background: transparent; color: #eaf2ff; border: 1.5px solid #47c0ff; border-radius: 12px; padding: 12px 24px; font-weight: 750; }
    QPushButton.OutlineGlow:hover { background: rgba(71,192,255,0.12); border-color: #6ce3ff; }
    )";
    setStyleSheet(styles);
}

QWidget* AppWindow::crearPaginaPrincipal() {
    auto* central = new QWidget(this);
    auto* layout = new QVBoxLayout(central);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(16);

    layout->addWidget(crearHeroSection());
    layout->addWidget(crearTarjetaDB());
    layout->addWidget(crearTarjetaAcciones());
    layout->addWidget(crearTarjetaLog(), 1);
    return central;
}

QWidget* AppWindow::crearHeroSection() {
    auto* frame = new QFrame(this);
    frame->setObjectName("Card");
    auto* v = new QVBoxLayout(frame);
    v->setContentsMargins(20, 18, 20, 18);
    v->setSpacing(6);

    auto* title = new QLabel("FOURIA", frame);
    title->setObjectName("HeroTitle");
    auto* subtitle = new QLabel("Sistema de reconocimiento de audio por huellas espectrales.", frame);
    subtitle->setObjectName("HeroSubtitle");

    v->addWidget(title);
    v->addWidget(subtitle);
    return frame;
}

QWidget* AppWindow::crearTarjetaDB() {
    auto* card = new QFrame(this);
    card->setObjectName("Card");
    auto* v = new QVBoxLayout(card);
    v->setContentsMargins(20, 16, 20, 16);
    v->setSpacing(10);

    auto* title = new QLabel("Base de datos de huellas", card);
    auto* desc = new QLabel("Crea o carga una base para almacenar fingerprints.", card);
    desc->setObjectName("HeroSubtitle");

    auto* fila = new QHBoxLayout();
    editNombreDB_ = new QLineEdit("mi_db", card);
    btnCargar_ = crearBotonPrimario("Cargar/Crear DB");
    fila->addWidget(editNombreDB_);
    fila->addWidget(btnCargar_);

    v->addWidget(title);
    v->addWidget(desc);
    v->addLayout(fila);
    return card;
}

QWidget* AppWindow::crearTarjetaAcciones() {
    auto* card = new QFrame(this);
    card->setObjectName("Card");
    auto* v = new QVBoxLayout(card);
    v->setContentsMargins(20, 16, 20, 16);
    v->setSpacing(10);

    auto* title = new QLabel("Acciones", card);
    auto* desc = new QLabel("Indexa canciones completas o selecciona un extracto para buscar.", card);
    desc->setObjectName("HeroSubtitle");

    auto* fila1 = new QHBoxLayout();
    btnIndexar_ = crearBotonPrimario("Indexar canciones");
    btnSeleccionarQuery_ = crearBotonSecundario("Seleccionar query");
    btnBuscar_ = crearBotonPrimario("Buscar");
    fila1->addWidget(btnIndexar_);
    fila1->addWidget(btnSeleccionarQuery_);
    fila1->addWidget(btnBuscar_);

    etiquetaQuery_ = new QLabel("Query: (ninguno)", card);
    barra_ = new QProgressBar(card);
    barra_->setRange(0, 100);
    barra_->setValue(0);

    v->addWidget(title);
    v->addWidget(desc);
    v->addLayout(fila1);
    v->addWidget(etiquetaQuery_);
    v->addWidget(barra_);
    return card;
}

QWidget* AppWindow::crearTarjetaLog() {
    auto* card = new QFrame(this);
    card->setObjectName("Card");
    auto* v = new QVBoxLayout(card);
    v->setContentsMargins(20, 16, 20, 16);
    v->setSpacing(10);

    auto* title = new QLabel("Registro", card);
    logTexto_ = new QTextEdit(card);
    logTexto_->setReadOnly(true);
    logTexto_->setPlaceholderText("Aquí verás el progreso de indexación y búsqueda...");

    v->addWidget(title);
    v->addWidget(logTexto_, 1);
    return card;
}

QPushButton* AppWindow::crearBotonPrimario(const QString& texto) {
    auto* b = new QPushButton(texto, this);
    b->setProperty("class", "Primary");
    b->style()->unpolish(b);
    b->style()->polish(b);
    return b;
}

QPushButton* AppWindow::crearBotonSecundario(const QString& texto) {
    auto* b = new QPushButton(texto, this);
    b->setProperty("class", "Secondary");
    b->style()->unpolish(b);
    b->style()->polish(b);
    return b;
}

QWidget* AppWindow::crearPantallaIntro() {
    auto* page = new QWidget(this);
    auto* v = new QVBoxLayout(page);
    v->setContentsMargins(36, 36, 36, 36);
    v->setSpacing(18);
    v->setAlignment(Qt::AlignCenter);

    logoIntro_ = new QLabel(page);
    logoIntro_->setAlignment(Qt::AlignCenter);
    QPixmap logo = cargarLogo();
    if (!logo.isNull()) {
        logoIntro_->setPixmap(logo.scaled(600, 600, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    } else {
        logoIntro_->setText("FOURIA");
        logoIntro_->setStyleSheet("color:#EAF2FF; font-size:40px; font-weight:800;");
    }

    btnComenzar_ = crearBotonSecundario("Comenzar");
    btnComenzar_->setProperty("class", "OutlineGlow");
    btnComenzar_->style()->unpolish(btnComenzar_);
    btnComenzar_->style()->polish(btnComenzar_);
    btnComenzar_->setFixedWidth(220);
    QFont fontBoton = btnComenzar_->font();
    fontBoton.setPointSize(14);
    btnComenzar_->setFont(fontBoton);

    v->addStretch();
    v->addWidget(logoIntro_);
    v->addSpacing(40);
    v->addWidget(btnComenzar_, 0, Qt::AlignCenter);
    v->addStretch();

    return page;
}

void AppWindow::mostrarMain() {
    if (mediaPlayer_) {
        mediaPlayer_->stop();
        mediaPlayer_->setPosition(0);
    }
    if (stack_ && paginaMain_) {
        stack_->setCurrentWidget(paginaMain_);
    }
}

QPixmap AppWindow::cargarLogo() const {
    QString rutaLogo = QDir(QCoreApplication::applicationDirPath()).filePath("../../img/logo_fouria.jpg");
    QPixmap pix(QDir::cleanPath(rutaLogo));
    return pix;
}

void AppWindow::log(const QString& texto) {
    logTexto_->append(texto);
}

void AppWindow::actualizarProgreso(double valor01) {
    int val = static_cast<int>(valor01 * 100.0);
    barra_->setValue(val);
}

void AppWindow::onCargarDB() {
    rutaDB_ = editNombreDB_->text();
    if (rutaDB_.isEmpty()) {
        QMessageBox::warning(this, "DB", "Ingresa un nombre de base");
        return;
    }
    if (baseDatos_->cargar(rutaDB_.toStdString())) {
        log("DB cargada: " + rutaDB_);
    } else {
        log("No existe, se creará al guardar: " + rutaDB_);
    }
    baseDatos_->mostrarInfo();
}

Resultado<RegistroCancion> AppWindow::procesarArchivoParaIndexar(const QString& ruta) {
    auto lector = ServicioProcesamientoFactory::crearLectorAudio(observable_);
    auto resultadoAudio = lector->leer(ruta.toStdString());
    if (!resultadoAudio.esExitoso()) {
        return Resultado<RegistroCancion>::error(resultadoAudio.mensajeError());
    }
    auto audio = resultadoAudio.valor();

    Espectrograma::Configuracion configEspectro;
    configEspectro.tamanoVentana = 1024;
    configEspectro.solapamiento = 512;
    configEspectro.aplicarHamming = true;
    auto espectrograma = Espectrograma::calcular(audio, configEspectro);

    DetectorPicos::Configuracion configPicos;
    configPicos.umbralMagnitud = 0.1;
    configPicos.vecinosLocales = 3;
    configPicos.picosPorBanda = 5;
    configPicos.usarAdaptativo = true;
    configPicos.percentilUmbral = 75.0;
    auto resultadoPicos = DetectorPicos::detectarPicos(espectrograma, configPicos);
    auto picosFiltrados = DetectorPicos::filtrarPicos(resultadoPicos.picos, 0.15, 100.0, 5000.0);

    GeneradorHashes::Configuracion configHashes;
    configHashes.ventanaTemporalMs = 2000.0;
    configHashes.maxPicosObjetivo = 5;
    configHashes.frecuenciaMinima = 30.0;
    configHashes.frecuenciaMaxima = 5000.0;
    auto resultadoHashes = GeneradorHashes::generarHashes(picosFiltrados, configHashes);

    RegistroCancion reg;
    reg.nombreCancion = QFileInfo(ruta).fileName().toStdString();
    reg.rutaArchivo = ruta.toStdString();
    reg.duracion = audio.duracion;
    reg.hashes = std::move(resultadoHashes.hashes);
    return Resultado<RegistroCancion>::ok(std::move(reg));
}

void AppWindow::onIndexarCanciones() {
    QStringList archivos = QFileDialog::getOpenFileNames(this, "Selecciona WAV", QString(), "Audio (*.wav)");
    if (archivos.isEmpty()) return;
    if (rutaDB_.isEmpty()) {
        rutaDB_ = editNombreDB_->text();
    }
    if (rutaDB_.isEmpty()) {
        QMessageBox::warning(this, "DB", "Primero define un nombre de base");
        return;
    }

    int ok = 0, fail = 0;
    for (const auto& archivo : archivos) {
        log("Indexando " + archivo);
        auto res = procesarArchivoParaIndexar(archivo);
        if (res.esExitoso()) {
            const auto& reg = res.valor();
            baseDatos_->agregarCancion(reg.nombreCancion, reg.rutaArchivo, reg.duracion, reg.hashes);
            ok++;
        } else {
            log("Error: " + QString::fromStdString(res.mensajeError()));
            fail++;
        }
    }

    baseDatos_->guardar(rutaDB_.toStdString());
    log(QString("Indexación completada. Ok=%1 Fail=%2").arg(ok).arg(fail));
}

std::vector<GeneradorHashes::Hash> AppWindow::procesarQueryHashes(const QString& ruta) {
    auto lector = ServicioProcesamientoFactory::crearLectorAudio(observable_);
    auto resultadoAudio = lector->leer(ruta.toStdString());
    if (!resultadoAudio.esExitoso()) {
        throw std::runtime_error(resultadoAudio.mensajeError());
    }
    auto audio = resultadoAudio.valor();

    Espectrograma::Configuracion configEspectro;
    configEspectro.tamanoVentana = 1024;
    configEspectro.solapamiento = 512;
    configEspectro.aplicarHamming = true;
    auto espectrograma = Espectrograma::calcular(audio, configEspectro);

    DetectorPicos::Configuracion configPicos;
    configPicos.umbralMagnitud = 0.1;
    configPicos.vecinosLocales = 3;
    configPicos.picosPorBanda = 5;
    configPicos.usarAdaptativo = true;
    auto resultadoPicos = DetectorPicos::detectarPicos(espectrograma, configPicos);
    auto picosFiltrados = DetectorPicos::filtrarPicos(resultadoPicos.picos, 0.15, 100.0, 5000.0);

    GeneradorHashes::Configuracion configHashes;
    configHashes.ventanaTemporalMs = 2000.0;
    configHashes.maxPicosObjetivo = 5;
    auto resultadoHashes = GeneradorHashes::generarHashes(picosFiltrados, configHashes);
    return resultadoHashes.hashes;
}

void AppWindow::onSeleccionarQuery() {
    QString archivo = QFileDialog::getOpenFileName(this, "Selecciona query WAV", QString(), "Audio (*.wav)");
    if (archivo.isEmpty()) return;
    rutaQuery_ = archivo;
    etiquetaQuery_->setText("Query: " + archivo);
}

void AppWindow::onBuscar() {
    if (rutaDB_.isEmpty()) {
        QMessageBox::warning(this, "DB", "Carga o define una base de datos primero");
        return;
    }
    if (!baseDatos_->cargar(rutaDB_.toStdString())) {
        QMessageBox::warning(this, "DB", "No se pudo cargar la base. Indexa primero.");
        return;
    }
    if (rutaQuery_.isEmpty()) {
        QMessageBox::warning(this, "Query", "Selecciona un archivo query WAV");
        return;
    }

    try {
        auto hashesQuery = procesarQueryHashes(rutaQuery_);
        if (hashesQuery.empty()) {
            QMessageBox::warning(this, "Query", "No se generaron hashes del query");
            return;
        }

        BuscadorCanciones::Configuracion config;
        config.mostrarProgreso = false;
        auto observableBusqueda = std::make_shared<ProgresoObservable>();
        config.observableProgreso = observableBusqueda;
        BuscadorCanciones buscador(*baseDatos_, config);
        auto resultado = buscador.buscar(hashesQuery);

        QString msg;
        if (!resultado.encontrado) {
            msg = "No se encontró coincidencia";
        } else {
            msg = QString("Coincidencia: %1 (confianza %2%) en %3 s")
                      .arg(QString::fromStdString(resultado.nombreCancion))
                      .arg(resultado.confianza, 0, 'f', 1)
                      .arg(resultado.offsetSegundos, 0, 'f', 2);
        }
        log(msg);
        QMessageBox::information(this, "Resultado", msg);

    } catch (const std::exception& e) {
        QMessageBox::critical(this, "Error", e.what());
    }
}

void AppWindow::reproducirSonidoFondo() {
    QString rutaSonido = QDir(QCoreApplication::applicationDirPath()).filePath("../../audio/background.mp3");
    rutaSonido = QDir::cleanPath(rutaSonido);
    
    mediaPlayer_->setSource(QUrl::fromLocalFile(rutaSonido));
    auto* audioOutput = new QAudioOutput(this);
    audioOutput->setVolume(30); // Volumen al 30%
    mediaPlayer_->setAudioOutput(audioOutput);
    mediaPlayer_->play();
    mediaPlayer_->setLoops(QMediaPlayer::Infinite); // Reproducir en bucle
}

void AppWindow::inicializarSonidosUI() {
    auto rutaStart = QDir(QCoreApplication::applicationDirPath()).filePath("../../audio/start.mp3");
    auto rutaClick = QDir(QCoreApplication::applicationDirPath()).filePath("../../audio/button.mp3");

    mediaStart_->setAudioOutput(audioStart_.get());
    mediaStart_->setSource(QUrl::fromLocalFile(QDir::cleanPath(rutaStart)));
    audioStart_->setVolume(0.4);

    mediaClick_->setAudioOutput(audioClick_.get());
    mediaClick_->setSource(QUrl::fromLocalFile(QDir::cleanPath(rutaClick)));
    audioClick_->setVolume(0.35);
}

void AppWindow::reproducirSonidoStart() {
    if (mediaStart_) {
        mediaStart_->stop();
        mediaStart_->setPosition(0);
        mediaStart_->play();
    }
}

void AppWindow::reproducirSonidoClick() {
    if (mediaClick_) {
        mediaClick_->stop();
        mediaClick_->setPosition(0);
        mediaClick_->play();
    }
}
