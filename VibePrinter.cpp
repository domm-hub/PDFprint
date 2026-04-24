#include "VibePrinter.h"
#include <QApplication>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFileDialog>
#include <QMessageBox>
#include <QPainter>
#include <QPrinterInfo>
#include <QDragEnterEvent>
#include <QMimeData>
#include <QFileInfo>
#include <QStatusBar>
#include <QScrollArea>

VibePrinter::VibePrinter(QWidget *parent) : QMainWindow(parent) {
    m_pdfDoc = new QPdfDocument(this);
    m_previewPrinter = new QPrinter(QPrinter::HighResolution);
    
    setAcceptDrops(true);
    setupUI();
    applyStyles();
    
    setWindowTitle("VibePrint Studio");
    resize(800, 600);
}

VibePrinter::~VibePrinter() {
    delete m_previewPrinter;
}

void VibePrinter::setupUI() {
    QWidget *centralWidget = new QWidget(this);
    QHBoxLayout *mainLayout = new QHBoxLayout(centralWidget);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // Scrollable Sidebar
    QScrollArea *scrollArea = new QScrollArea();
    scrollArea->setWidgetResizable(true);
    scrollArea->setFixedWidth(320);
    scrollArea->setObjectName("sidebarArea");
    
    QWidget *sidebar = new QWidget();
    sidebar->setObjectName("sidebar");
    QVBoxLayout *sideLayout = new QVBoxLayout(sidebar);
    sideLayout->setContentsMargins(15, 15, 15, 15);
    sideLayout->setSpacing(12);

    QLabel *logo = new QLabel("VIBEPRINT");
    logo->setObjectName("logo");
    sideLayout->addWidget(logo);

    sideLayout->addSpacing(5);

    QPushButton *loadBtn = new QPushButton("📂 OPEN PDF");
    loadBtn->setObjectName("primaryBtn");
    connect(loadBtn, &QPushButton::clicked, this, &VibePrinter::loadPdf);
    sideLayout->addWidget(loadBtn);

    m_fileInfoLabel = new QLabel("No file loaded");
    m_fileInfoLabel->setWordWrap(true);
    m_fileInfoLabel->setObjectName("infoLabel");
    sideLayout->addWidget(m_fileInfoLabel);

    // Settings Group
    auto addSection = [&](const QString &title, QWidget *widget, QBoxLayout *layout) {
        QLabel *label = new QLabel(title);
        label->setObjectName("sectionLabel");
        layout->addWidget(label);
        layout->addWidget(widget);
    };

    m_printerListCombo = new QComboBox();
    for (const QPrinterInfo &info : QPrinterInfo::availablePrinters()) {
        m_printerListCombo->addItem(info.printerName());
    }
    connect(m_printerListCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &VibePrinter::onPrinterChanged);
    addSection("PRINTER", m_printerListCombo, sideLayout);

    m_pageSetCombo = new QComboBox();
    m_pageSetCombo->addItems({"All Pages", "Odd Pages Only", "Even Pages Only"});
    connect(m_pageSetCombo, &QComboBox::currentIndexChanged, [this]() {
        m_previewWidget->updatePreview();
    });
    addSection("PAGE RANGE", m_pageSetCombo, sideLayout);

    m_orientationCombo = new QComboBox();
    m_orientationCombo->addItems({"Portrait", "Landscape"});
    connect(m_orientationCombo, &QComboBox::currentIndexChanged, [this]() {
        m_previewWidget->updatePreview();
    });
    addSection("ORIENTATION", m_orientationCombo, sideLayout);

    m_manualDuplexCheck = new QCheckBox("Manual Duplex Mode");
    sideLayout->addWidget(m_manualDuplexCheck);

    m_edgeFlipCombo = new QComboBox();
    m_edgeFlipCombo->addItems({"Long Edge (Book)", "Short Edge (Tablet)"});
    addSection("FLIP STYLE", m_edgeFlipCombo, sideLayout);

    // Collapsible Advanced Options
    m_advancedToggleBtn = new QPushButton("Advanced Options ▾");
    m_advancedToggleBtn->setObjectName("toggleBtn");
    m_advancedToggleBtn->setCheckable(true);
    connect(m_advancedToggleBtn, &QPushButton::clicked, this, &VibePrinter::toggleAdvancedOptions);
    sideLayout->addWidget(m_advancedToggleBtn);

    m_advancedContainer = new QWidget();
    QVBoxLayout *advLayout = new QVBoxLayout(m_advancedContainer);
    advLayout->setContentsMargins(0, 0, 0, 0);
    advLayout->setSpacing(10);
    m_advancedContainer->setVisible(false);

    m_upsideDownCheck = new QCheckBox("Upside Down (180°)");
    connect(m_upsideDownCheck, &QCheckBox::toggled, [this]() { m_previewWidget->updatePreview(); });
    advLayout->addWidget(m_upsideDownCheck);

    m_pagesPerSheetCombo = new QComboBox();
    m_pagesPerSheetCombo->addItems({"1 Page per Sheet", "2 Pages per Sheet", "4 Pages per Sheet"});
    connect(m_pagesPerSheetCombo, &QComboBox::currentIndexChanged, [this]() { m_previewWidget->updatePreview(); });
    addSection("N-UP LAYOUT", m_pagesPerSheetCombo, advLayout);

    QHBoxLayout *zoomLayout = new QHBoxLayout();
    m_zoomSpinBox = new QSpinBox();
    m_zoomSpinBox->setRange(10, 500);
    m_zoomSpinBox->setValue(100);
    m_zoomSpinBox->setSuffix("%");
    connect(m_zoomSpinBox, &QSpinBox::valueChanged, [this](int) {
        m_previewWidget->updatePreview();
    });
    zoomLayout->addWidget(new QLabel("ZOOM:"));
    zoomLayout->addWidget(m_zoomSpinBox);
    advLayout->addLayout(zoomLayout);

    sideLayout->addWidget(m_advancedContainer);

    sideLayout->addStretch();

    m_printBtn = new QPushButton("🚀 PRINT NOW");
    m_printBtn->setObjectName("printBtn");
    connect(m_printBtn, &QPushButton::clicked, this, &VibePrinter::executePrint);
    sideLayout->addWidget(m_printBtn);

    scrollArea->setWidget(sidebar);

    // Preview Area
    m_previewWidget = new QPrintPreviewWidget(m_previewPrinter, this);
    m_previewWidget->setObjectName("previewArea");
    connect(m_previewWidget, &QPrintPreviewWidget::paintRequested, this, &VibePrinter::updatePreviewReq);

    mainLayout->addWidget(scrollArea);
    mainLayout->addWidget(m_previewWidget, 1);

    setCentralWidget(centralWidget);
    
    statusBar()->showMessage("Ready for some vibes.");
    if (m_printerListCombo->count() > 0) onPrinterChanged(0);
}

void VibePrinter::toggleAdvancedOptions() {
    bool checked = m_advancedToggleBtn->isChecked();
    m_advancedContainer->setVisible(checked);
    m_advancedToggleBtn->setText(checked ? "Advanced Options ▴" : "Advanced Options ▾");
}

void VibePrinter::applyStyles() {
    setStyleSheet(R"(
        QMainWindow { background-color: #0F0F0F; }
        #sidebarArea { border: none; background-color: #1A1A1A; border-right: 1px solid #333; }
        #sidebar { background-color: #1A1A1A; }
        #logo { color: #5865F2; font-size: 18px; font-weight: 900; letter-spacing: 1px; }
        #sectionLabel { color: #555; font-size: 9px; font-weight: bold; margin-top: 5px; text-transform: uppercase; }
        #infoLabel { color: #888; font-size: 10px; font-style: italic; }
        
        QLabel { color: #DDD; font-family: 'Segoe UI', sans-serif; }
        
        QComboBox, QSpinBox { 
            background-color: #252525; color: white; border: 1px solid #333; 
            border-radius: 4px; padding: 4px; min-height: 16px; font-size: 10px;
        }
        
        QCheckBox { color: #DDD; spacing: 8px; font-size: 10px; }
        QCheckBox::indicator { width: 14px; height: 14px; border-radius: 3px; border: 1px solid #444; background-color: #252525; }
        QCheckBox::indicator:checked { background-color: #5865F2; border-color: #5865F2; }

        QPushButton { 
            background-color: #333; color: white; border-radius: 5px; 
            padding: 6px; font-weight: bold; font-size: 10px;
        }
        QPushButton:hover { background-color: #444; }
        
        #toggleBtn { background-color: transparent; border: 1px solid #333; color: #777; text-align: left; padding-left: 10px; font-size: 10px; }
        #toggleBtn:hover { color: #BBB; border-color: #444; }
        
        #primaryBtn { background-color: #2D2D2D; border: 1px solid #444; }
        #printBtn { background-color: #5865F2; color: white; border-radius: 8px; padding: 10px; font-size: 12px; margin-top: 5px; }
        
        QScrollBar:vertical { border: none; background: #1A1A1A; width: 6px; }
        QScrollBar::handle:vertical { background: #333; border-radius: 3px; }
        QScrollBar::add-line, QScrollBar::sub-line { height: 0; }
    )");
}


void VibePrinter::loadPdf() {
    QString filePath = QFileDialog::getOpenFileName(this, "Select PDF", "", "PDF Files (*.pdf)");
    if (!filePath.isEmpty()) {
        loadPdfPath(filePath);
    }
}

void VibePrinter::loadPdfPath(const QString &path) {
    m_pdfDoc->load(path);
    if (m_pdfDoc->status() == QPdfDocument::Status::Ready) {
        QFileInfo info(path);
        m_fileInfoLabel->setText(QString("📄 %1\n(%2 pages)").arg(info.fileName()).arg(m_pdfDoc->pageCount()));
        m_previewWidget->updatePreview();
        statusBar()->showMessage("PDF Loaded: " + info.fileName());
    } else {
        QMessageBox::critical(this, "Error", "Failed to load PDF. Might be corrupted or encrypted, bro.");
    }
}

void VibePrinter::dragEnterEvent(QDragEnterEvent *event) {
    if (event->mimeData()->hasUrls()) {
        event->acceptProposedAction();
    }
}

void VibePrinter::dropEvent(QDropEvent *event) {
    const QMimeData *mimeData = event->mimeData();
    if (mimeData->hasUrls()) {
        QString path = mimeData->urls().at(0).toLocalFile();
        if (path.endsWith(".pdf", Qt::CaseInsensitive)) {
            loadPdfPath(path);
        }
    }
}

void VibePrinter::updatePreviewReq(QPrinter *printer) {
    drawPages(printer);
}

QList<int> VibePrinter::getPages(const QString& filter) {
    QList<int> pages;
    if (m_pdfDoc->status() != QPdfDocument::Status::Ready) return pages;

    int count = m_pdfDoc->pageCount();
    for (int i = 0; i < count; ++i) {
        bool isOdd = ((i + 1) % 2 != 0);
        if (filter.contains("All") ||
           (filter.contains("Odd") && isOdd) ||
           (filter.contains("Even") && !isOdd)) {
            pages.append(i);
        }
    }
    return pages;
}

void VibePrinter::drawPages(QPrinter *printer, QList<int> pages) {
    if (m_pdfDoc->status() != QPdfDocument::Status::Ready) return;
    
    if (pages.isEmpty()) {
        pages = getPages(m_pageSetCombo->currentText());
    }
    if (pages.isEmpty()) return;

    // Set Orientation
    if (m_orientationCombo->currentText() == "Landscape") {
        printer->setPageOrientation(QPageLayout::Landscape);
    } else {
        printer->setPageOrientation(QPageLayout::Portrait);
    }

    QPainter painter(printer);
    double zoom = m_zoomSpinBox->value() / 100.0;
    int nUp = 1;
    int index = m_pagesPerSheetCombo->currentIndex();
    if (index == 1) nUp = 2;
    else if (index == 2) nUp = 4;

    int cols = (nUp == 4) ? 2 : nUp;
    int rows = (nUp == 4) ? 2 : 1;

    for (int i = 0; i < pages.size(); i += nUp) {
        if (i > 0) printer->newPage();
        
        for (int j = 0; j < nUp && (i + j) < pages.size(); ++j) {
            int pageIndex = pages[i + j];
            QSizeF ptSize = m_pdfDoc->pagePointSize(pageIndex);
            
            double res = printer->resolution();
            QRect pageRect = printer->pageRect(QPrinter::DevicePixel).toRect();
            
            // Calculate slot size for N-up
            int slotW = pageRect.width() / cols;
            int slotH = pageRect.height() / rows;
            
            // Calculate image size to fit slot
            QSize targetSize = (ptSize * (res / 72.0) * zoom).toSize();
            targetSize.scale(slotW, slotH, Qt::KeepAspectRatio);
            
            QImage img = m_pdfDoc->render(pageIndex, targetSize);
            
            // Handle Rotation
            if (m_upsideDownCheck->isChecked()) {
                img = img.transformed(QTransform().rotate(180));
            }

            // Position in grid
            int col = j % cols;
            int row = j / cols;
            int x = (col * slotW) + (slotW - img.width()) / 2;
            int y = (row * slotH) + (slotH - img.height()) / 2;
            
            painter.drawImage(x, y, img);
        }
    }
}

void VibePrinter::onPrinterChanged(int index) {
    if (index < 0) return;
    QString name = m_printerListCombo->itemText(index);
    QPrinterInfo info = QPrinterInfo::printerInfo(name);
    
    bool supportsAuto = info.supportedDuplexModes().contains(QPrinter::DuplexAuto);
    
    if (supportsAuto) {
        statusBar()->showMessage(name + " supports Auto Duplex! 🚀");
        m_manualDuplexCheck->setChecked(false);
        m_manualDuplexCheck->setToolTip("This printer can do it automatically. Uncheck for Auto mode.");
    } else {
        statusBar()->showMessage(name + " requires Manual Duplex. 🛠️");
        m_manualDuplexCheck->setChecked(true);
        m_manualDuplexCheck->setToolTip("Manual flipping required for this model.");
    }
}

QString VibePrinter::getManualDuplexInstructions(const QString &printerName) {
    QString edge = m_edgeFlipCombo->currentText().contains("Long") ? "LONG EDGE" : "SHORT EDGE";
    
    // Heuristic based on common printer types
    bool isInkjet = printerName.contains("Inkjet", Qt::CaseInsensitive) || 
                   printerName.contains("Epson", Qt::CaseInsensitive) ||
                   printerName.contains("Canon", Qt::CaseInsensitive);
    
    QString baseInstructions = "1. Take the stack from the output tray.\n";
    
    if (isInkjet) {
        // Most inkjets are top-loaders or front-loaders that need a specific flip
        baseInstructions += QString("2. Flip the stack over along the %1.\n").arg(edge);
        baseInstructions += "3. Place it back so the PRINTED SIDE is facing you (or as your manual says).\n";
    } else {
        // Most Lasers (HP, Brother)
        baseInstructions += QString("2. Flip the stack over along the %1.\n").arg(edge);
        baseInstructions += "3. Re-insert into the tray with the BLANK SIDE facing up.\n";
    }
    
    baseInstructions += "4. Ensure the TOP of the pages enters the printer first.";
    
    return baseInstructions;
}

void VibePrinter::executePrint() {
    if (m_pdfDoc->status() != QPdfDocument::Status::Ready) {
        QMessageBox::warning(this, "No PDF", "Load a PDF first, chief.");
        return;
    }

    QString selectedPrinter = m_printerListCombo->currentText();
    QPrinterInfo info = QPrinterInfo::printerInfo(selectedPrinter);
    
    if (!m_manualDuplexCheck->isChecked() && info.supportedDuplexModes().contains(QPrinter::DuplexAuto)) {
        statusBar()->showMessage("Printing with AUTO DUPLEX...");
        QList<int> pages = getPages(m_pageSetCombo->currentText());
        sendToRealPrinter(pages, selectedPrinter, QPrinter::DuplexAuto);
    } 
    else if (m_manualDuplexCheck->isChecked()) {
        QList<int> oddPages = getPages("Odd Pages Only");
        sendToRealPrinter(oddPages, selectedPrinter);

        QString instructions = getManualDuplexInstructions(selectedPrinter);
        QMessageBox::information(this, "Manual Duplex - Step 1 Done",
            "ODD PAGES PRINTED.\n\n" + instructions + "\n\nClick OK to print back sides.");

        QList<int> evenPages = getPages("Even Pages Only");
        std::reverse(evenPages.begin(), evenPages.end());
        sendToRealPrinter(evenPages, selectedPrinter);
    } else {
        QList<int> pages = getPages(m_pageSetCombo->currentText());
        sendToRealPrinter(pages, selectedPrinter);
    }
    
    statusBar()->showMessage("Job sent. Check the tray!");
}

void VibePrinter::sendToRealPrinter(QList<int> pages, const QString& name, QPrinter::DuplexMode duplex) {
    if (pages.isEmpty()) return;
    QPrinter realPrinter(QPrinter::HighResolution);
    realPrinter.setPrinterName(name);
    realPrinter.setDocName("VibePrint Job");
    
    // Set Orientation for real printer
    if (m_orientationCombo->currentText() == "Landscape") {
        realPrinter.setPageOrientation(QPageLayout::Landscape);
    } else {
        realPrinter.setPageOrientation(QPageLayout::Portrait);
    }

    if (duplex != QPrinter::DuplexNone) {
        realPrinter.setDuplex(duplex);
    }
    
    drawPages(&realPrinter, pages);
}

void VibePrinter::updateStatus() {
    // Optional: dynamic status updates
}
