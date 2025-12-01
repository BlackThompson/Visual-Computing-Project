#include <QApplication>

#include "ui/main_window.hpp"

/**
 * @brief Qt entry point for the Sketch-Based 3D Shape Generation application.
 *
 * The main window provides:
 *  - A sketch panel (image loading and drawing canvas).
 *  - Controls for contour extraction and simplification.
 *  - Controls for 3D mesh generation (extrusion / revolution).
 *  - Buttons to run the three experiments and export OBJ / CSV results.
 */
int main(int argc, char* argv[])
{
    QApplication app(argc, argv);

    // Apply a simple dark theme and modernized widget styling for a cleaner UI.
    app.setStyleSheet(R"(
        QWidget {
            background-color: #202124;
            color: #e8eaed;
            font-family: "Segoe UI", "Ubuntu", sans-serif;
            font-size: 11pt;
        }

        QMainWindow {
            background-color: #202124;
        }

        QGroupBox {
            border: 1px solid #3c4043;
            border-radius: 6px;
            margin-top: 8px;
            padding: 8px 8px 10px 8px;
            font-weight: 600;
        }

        QGroupBox::title {
            subcontrol-origin: margin;
            left: 10px;
            padding: 0 4px;
        }

        QPushButton {
            background-color: #3c4043;
            border: 1px solid #5f6368;
            border-radius: 4px;
            padding: 6px 12px;
        }

        QPushButton:hover {
            background-color: #5f6368;
        }

        QPushButton:pressed {
            background-color: #8ab4f8;
            border-color: #8ab4f8;
            color: #202124;
        }

        QLabel#SectionLabel {
            color: #9aa0a6;
            font-size: 9pt;
            font-weight: 600;
        }

        QLabel#MetricsLabel {
            color: #9aa0a6;
            font-size: 10pt;
        }

        QComboBox, QSpinBox, QDoubleSpinBox, QLineEdit, QAbstractSpinBox {
            background-color: #2b2f33;
            border: 1px solid #80868b;
            border-radius: 4px;
            padding: 2px 6px;
            color: #e8eaed;
            selection-background-color: #8ab4f8;
            selection-color: #202124;
        }

        QComboBox::drop-down, QAbstractSpinBox::up-button, QAbstractSpinBox::down-button {
            background-color: #3c4043;
            border: none;
        }

        QComboBox::item:selected {
            background-color: #5f6368;
        }
    )");

    MainWindow w;
    w.resize(1280, 720);
    w.show();

    return app.exec();
}


