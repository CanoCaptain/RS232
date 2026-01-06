#include <QSerialPort>
#include <QSerialPortInfo>
#include <QDebug>
#include <QObject>

class QtSerialPort : public QObject {
    Q_OBJECT
    
public:
    QtSerialPort(QObject* parent = nullptr);
    ~QtSerialPort();
    
    bool connect(const QString& portName, qint32 baudRate = QSerialPort::Baud9600,
                 QSerialPort::DataBits dataBits = QSerialPort::Data8,
                 QSerialPort::Parity parity = QSerialPort::NoParity,
                 QSerialPort::StopBits stopBits = QSerialPort::OneStop,
                 QSerialPort::FlowControl flowControl = QSerialPort::NoFlowControl);
    
    void disconnect();
    bool isConnected() const;
    
    bool write(const QByteArray& data);
    QByteArray readAll();
    
    // Tìm tất cả cổng COM có sẵn
    static QStringList availablePorts();
    
signals:
    void dataReceived(const QByteArray& data);
    void errorOccurred(const QString& error);
    
private slots:
    void handleReadyRead();
    void handleError(QSerialPort::SerialPortError error);
    
private:
    QSerialPort* serialPort;
    bool connected;
};