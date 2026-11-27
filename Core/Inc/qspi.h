/*
 * qspi.h
 *
 *  Created on: Mar 11, 2026
 *      Author: Rakindup
 */

#ifndef INC_QSPI_H_
#define INC_QSPI_H_

uint32_t QSPI_EraseSector(uint32_t SectorAddress);
uint32_t QSPI_EraseSubSector(uint32_t SubSectorAddress);
uint32_t QSPI_EnableMemoryMappedMode(void);
uint32_t QSPI_DisableMemoryMappedMode(void);
uint32_t QSPI_WritePage(uint8_t* pData, uint32_t WriteAddr, uint32_t Size);


#endif /* INC_QSPI_H_ */