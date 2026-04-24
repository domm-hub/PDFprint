#ifndef VIBEPRINTER_H
#define VIBEPRINTER_H

#include <QMainWindow>
#include <QPdfDocument>
#include <QPrinter>
#include <QPrintPreviewWidget>
#include <QComboBox>
#include <QCheckBox>
#include <QSpinBox>
#include <QLabel>
#include <QPushButton>

class VibePrinter : public QMainWindow {
    Q_OBJECT

public:
    VibePrinter(QWidget *parent = nullptr);
    ~VibePrinter();

protected:
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dropEvent(QDropEvent *event) override;

private slots:
    void loadPdf();
    void loadPdfPath(const QString &path);
    void updatePreviewReq(QPrinter *printer);
    void executePrint();
    void updateStatus();
    void onPrinterChanged(int index);
    void toggleAdvancedOptions();

private:
    void setupUI();
    void applyStyles();
    QList<int> getPages(const QString& filter);
    void drawPages(QPrinter *printer, QList<int> pages = QList<int>());
    void sendToRealPrinter(QList<int> pages, const QString& name, QPrinter::DuplexMode duplex = QPrinter::DuplexNone);
    QString getManualDuplexInstructions(const QString &printerName);

    QPdfDocument *m_pdfDoc;
    QPrinter *m_previewPrinter;
    QPrintPreviewWidget *m_previewWidget;
    
    QComboBox *m_printerListCombo;
    QCheckBox *m_manualDuplexCheck;
    QComboBox *m_edgeFlipCombo;
    QComboBox *m_pageSetCombo;
    QSpinBox *m_zoomSpinBox;
    QCheckBox *m_upsideDownCheck;
    QComboBox *m_pagesPerSheetCombo;
    QComboBox *m_orientationCombo;
    
    QWidget *m_advancedContainer;
    QPushButton *m_advancedToggleBtn;
    
    QLabel *m_statusLabel;
    QLabel *m_fileInfoLabel;
    QPushButton *m_printBtn;
};

#endif // VIBEPRINTER_H
