#ifndef GUI_APPWINDOW_H
#define GUI_APPWINDOW_H

#include <QMainWindow>
#include <memory>
#include <vector>
#include <QMediaPlayer>
#include <QSoundEffect>
#include <QAudioOutput>
#include "../../model/busqueda/BuscadorCanciones.h"
#include "../../controller/services/Progreso.h"
#include "../../controller/services/Resultado.h"
#include "../../controller/services/Tipos.h"

class QPushButton;
class QLineEdit;
class QTextEdit;
class QProgressBar;
class QLabel;
class QFrame;
class QStackedLayout;

class AppWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit AppWindow(QWidget* parent = nullptr);

private slots:
    void onCargarDB();
    void onIndexarCanciones();
    void onSeleccionarQuery();
    void onBuscar();

private:
    void log(const QString& texto);
    void actualizarProgreso(double valor01);
    Resultado<RegistroCancion> procesarArchivoParaIndexar(const QString& ruta);
    std::vector<GeneradorHashes::Hash> procesarQueryHashes(const QString& ruta);

    // Helpers de UI
    void aplicarTema();
    QWidget* crearPaginaPrincipal();
    QWidget* crearHeroSection();
    QWidget* crearTarjetaDB();
    QWidget* crearTarjetaAcciones();
    QWidget* crearTarjetaLog();
    QPushButton* crearBotonPrimario(const QString& texto);
    QPushButton* crearBotonSecundario(const QString& texto);
    QWidget* crearPantallaIntro();
    void mostrarMain();
    QPixmap cargarLogo() const;
    void reproducirSonidoFondo();
    void inicializarSonidosUI();
    void reproducirSonidoStart();
    void reproducirSonidoClick();

    std::unique_ptr<BaseDatosHashes> baseDatos_;
    QString rutaDB_;
    QString rutaQuery_;

    std::shared_ptr<ProgresoObservable> observable_;
    std::unique_ptr<QMediaPlayer> mediaPlayer_;
    std::unique_ptr<QMediaPlayer> mediaStart_;
    std::unique_ptr<QMediaPlayer> mediaClick_;
    std::unique_ptr<QAudioOutput> audioStart_;
    std::unique_ptr<QAudioOutput> audioClick_;

    QLineEdit* editNombreDB_;
    QTextEdit* logTexto_;
    QProgressBar* barra_;
    QLabel* etiquetaQuery_;
    QPushButton* btnCargar_;
    QPushButton* btnIndexar_;
    QPushButton* btnSeleccionarQuery_;
    QPushButton* btnBuscar_;
    QPushButton* btnComenzar_;
    QLabel* logoIntro_;
    QStackedLayout* stack_;
    QWidget* paginaMain_;
    QWidget* paginaIntro_;
};

#endif
